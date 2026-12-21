/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#ifndef MIN2PHASE_SEARCH_H
#define MIN2PHASE_SEARCH_H 1

#include "coords.h"
#include <atomic>
#include <mutex>
#include <vector>

namespace min2phase {

    namespace tests { struct SearchTestAccess; }

    namespace detail {
        // Общий бюджет переходов ко второй фазе для всех задач одного solve().
        // Горячие проверки остановки и лучшей глубины lock-free; mutex нужен
        // только для атомарного резервирования probe и публикации результатов.
        class SolveCoordinator {
        public:
            struct Snapshot {
                int64_t probesStarted;
                int32_t bestLength;
                int64_t activeProbes;
                bool hasSolution;
                bool stopRequested;
                bool budgetExhausted;
            };

            SolveCoordinator(int32_t probeMax, int32_t probeMin, bool hasSolution = false)
                : probeMax_(probeMax), probeMin_(probeMin), hasSolution_(hasSolution) {}

            bool tryReserveProbe() {
                std::lock_guard<std::mutex> lock(mutex_);
                const int32_t limit = hasSolution_ ? probeMin_ : probeMax_;
                if (stopRequested_.load(std::memory_order_relaxed) ||
                    budgetExhausted_.load(std::memory_order_relaxed) || probesStarted_ >= limit) {
                    if (activeProbes_ == 0 && !stopRequested_.load(std::memory_order_relaxed))
                        budgetExhausted_.store(true, std::memory_order_release);
                    return false;
                }
                ++probesStarted_;
                ++activeProbes_;
                return true;
            }

            void completeProbe() {
                std::lock_guard<std::mutex> lock(mutex_);
                if (activeProbes_ > 0) --activeProbes_;
                const int32_t limit = hasSolution_ ? probeMin_ : probeMax_;
                if (activeProbes_ == 0 && probesStarted_ >= limit)
                    budgetExhausted_.store(true, std::memory_order_release);
            }

            void publishSolution(int32_t length) {
                std::lock_guard<std::mutex> lock(mutex_);
                hasSolution_ = true;
                const int32_t previous = bestLength_.load(std::memory_order_relaxed);
                if (length < previous)
                    bestLength_.store(length, std::memory_order_release);
                // После первого решения применяется probeMin, который может
                // быть больше probeMax. Уже зарезервированные probe завершаются.
                budgetExhausted_.store(probesStarted_ >= probeMin_, std::memory_order_release);
            }

            void requestStop() {
                stopRequested_.store(true, std::memory_order_release);
            }

            bool shouldStop() const {
                return stopRequested_.load(std::memory_order_acquire) ||
                       budgetExhausted_.load(std::memory_order_acquire);
            }

            bool shouldExploreLength(int32_t length) const {
                return !stopRequested_.load(std::memory_order_acquire) &&
                       length < bestLength_.load(std::memory_order_acquire);
            }

            int32_t bestLength() const {
                return bestLength_.load(std::memory_order_acquire);
            }

            Snapshot snapshot() const {
                std::lock_guard<std::mutex> lock(mutex_);
                return {probesStarted_, bestLength_.load(std::memory_order_relaxed), activeProbes_,
                        hasSolution_, stopRequested_.load(std::memory_order_relaxed),
                        budgetExhausted_.load(std::memory_order_relaxed)};
            }

        private:
            const int32_t probeMax_;
            const int32_t probeMin_;
            mutable std::mutex mutex_;
            int64_t probesStarted_ = 0;
            int64_t activeProbes_ = 0;
            std::atomic<int32_t> bestLength_{info::MAX_LENGTH + 1};
            bool hasSolution_ = false; // защищено mutex_
            std::atomic<bool> stopRequested_{false};
            std::atomic<bool> budgetExhausted_{false};
        };

        // Внутренний снимок обычного DFS первой фазы. Не является публичным API.
        struct Phase1FrontierState {
            coords::CoordCube node;
            uint16_t symmetryMask = 0;
            int8_t remainingDepth = 0;
            int8_t lastAxis = -1;
            int8_t phase1Depth = 0;
            int8_t length1 = 0;
            int8_t maxPhase2Depth = 0;
            int8_t urfIndex = 0;
            int8_t preMoveLength = 0;
            int8_t maxPreMoves = 0;
            int8_t pathLength = 0;
            CubieCube phase1Base;
            int8_t pathMoves[info::MAX_LENGTH] = {};
            int8_t preMoves[info::MAX_LENGTH] = {};
            bool allowShorter = false;
            int64_t selfSym = 0;
            int8_t conjMask = 0;
            int8_t solutionLimit = 0;
            int32_t probe = 0;
            int32_t probeMax = 0;
            int32_t probeMin = 0;
            int8_t verbose = 0;
            CubieCube::OutputFormat solution;
        };
    }

    class Search {
    private:
        friend struct tests::SearchTestAccess;

        const info::InfoTables& infoTables_;
        const coords::CoordinateTables& coordinateTables_;

        static const int8_t MAX_PRE_MOVES = 20;
        static const int8_t MIN_P1LENGTH_PRE = 7;

        coords::CoordCube nodeUD[MAX_PRE_MOVES + 1]{};
        coords::CoordCube nodeRL[MAX_PRE_MOVES + 1]{};
        coords::CoordCube nodeFB[MAX_PRE_MOVES + 1]{};

        CubieCube urfCubieCube[info::N_BASIC_MOVES];
        coords::CoordCube urfCoordCube[info::N_BASIC_MOVES]{};
        CubieCube phase1Cubie[MAX_PRE_MOVES + 1];
        CubieCube preMoveCubes[MAX_PRE_MOVES + 1];
        CubieCube solveCube;
        CubieCube::OutputFormat solution;

        int8_t move[info::MAX_LENGTH] = {0};
        int8_t preMoves[MAX_PRE_MOVES] = {0};

        uint8_t* movesUsed = nullptr;

        int64_t selfSym = 0;
        int8_t conjMask = 0;
        int8_t urfIdx = 0;
        int8_t length1 = 0;
        int8_t depth1 = 0;
        int8_t maxDep2 = 0;
        int8_t solLen = 0;
        int32_t probe = 0;
        int32_t probeMax = 0;
        int32_t probeMin = 0;
        int8_t verbose = 0;
        int8_t valid1 = 0;
        int8_t preMoveLen = 0;
        int8_t maxPreMoves = 0;

        bool allowShorter = false;

        // Внутренний сборщик фронтира; используется только для последовательного
        // построения и проверки разбиения дерева, не является публичным API.
        std::vector<detail::Phase1FrontierState>* frontierCollector_ = nullptr;
        int8_t frontierTargetDepth_ = -1;
        detail::SolveCoordinator* coordinator_ = nullptr; // не владеет; общий на время диспетчеризации

    public:

        Search(const info::InfoTables& infoTables, const coords::CoordinateTables& coordinateTables)
            : infoTables_(infoTables), coordinateTables_(coordinateTables) {}

        /**
         * Выполняет поиск решения. maxDepth ограничивает суммарную длину решения;
         * уменьшение этого значения сокращает пространство поиска, но повышает
         * вероятность не найти решение. probeMax ограничивает число проверяемых
         * кандидатов перехода ко второй фазе, а probeMin задаёт порог, после которого
         * поиск может завершиться при уже найденном решении. Флаги verbose управляют
         * форматом результата, например разделителем фаз или выводом обратной
         * последовательности ходов. Порядок цветов в строке задаётся ниже:
         * U1 -> U9 R1 -> R9 F1 -> F9 D1 -> D9 L1 -> L9 B1 -> B9
         * Решённый кубик: UUUUUUUUURRRRRRRRRFFFFFFFFFDDDDDDDDDLLLLLLLLLBBBBBBBBB
         *
         *             |************|
         *             |*U1**U2**U3*|
         *             |************|
         *             |*U4**U5**U6*|
         *             |************|
         *             |*U7**U8**U9*|
         *             |************|
         * ************|************|************|************|
         * *L1**L2**L3*|*F1**F2**F3*|*R1**R2**R3*|*B1**B2**B3*|
         * ************|************|************|************|
         * *L4**L5**L6*|*F4**F5**F6*|*R4**R5**R6*|*B4**B5**B6*|
         * ************|************|************|************|
         * *L7**L8**L9*|*F7**F8**F9*|*R7**R8**R9*|*B7**B8**B9*|
         * ************|************|************|************|
         *             |************|
         *             |*D1**D2**D3*|
         *             |************|
         *             |*D4**D5**D6*|
         *             |************|
         *             |*D7**D8**D9*|
         *             |************|
         *
         * @param facelet  : строка цветов граней в указанном выше порядке.
         * @param maxDepth : максимальная глубина решения (обычно от 20 до 31).
         * @param probeMax : максимальное число проверяемых кандидатов второй фазы.
         * @param probeMin : минимальное число проверяемых кандидатов перед ранним завершением.
         * @param verbose  : флаги формата выходной строки.
         * @param usedMoves: указатель для записи числа ходов.
         * @return         : строка с ходами решения; освободите её после использования.
         *                   
         */
        std::string solve(const std::string &facelets, int8_t maxDepth, int32_t probeMax, int32_t probeMin,
                          int8_t verbose, uint8_t *movesUsed);
        std::string solveParallel(const std::string& facelets, int8_t maxDepth, int32_t probeMax,
                                  int32_t probeMin, int8_t verbose, int32_t threads, uint8_t* movesUsed);

        int8_t verify(const std::string &facelets);

    private:
        void initSearch();
        detail::Phase1FrontierState capturePhase1Frontier(const coords::CoordCube& node,
                                                          uint16_t ssym, int8_t maxl, int8_t lm) const;
        void restorePhase1Frontier(const detail::Phase1FrontierState& state);

        std::string search();
        std::string parallelSearch(int32_t threads);

        int8_t phase1PreMoves(int8_t maxl, int8_t lm, CubieCube *cc, uint16_t ssym);

        int8_t phase1(coords::CoordCube *node, uint16_t ssym, int8_t maxl, int8_t lm);

        int8_t initPhase2Pre();

        int8_t initPhase2(uint16_t p2corn, int8_t p2csym, uint16_t p2edge, int8_t p2esym, int8_t p2mid, uint16_t edgei,
                          uint16_t corni);

        int8_t phase2(uint16_t edge, int8_t esym, uint16_t corn, int8_t csym, int8_t mid, int8_t maxl, int8_t depth,
                      int8_t lm);

        std::string searchOpt();

        int8_t phase1opt(coords::CoordCube ud, coords::CoordCube rl, coords::CoordCube fb, int64_t ssym, int8_t maxl, int8_t lm);
    };
}

#endif //MIN2PHASE_SEARCH_H