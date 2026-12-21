/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cstring>
#include <memory>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include <thread>
#include <atomic>
#include <set>
#include <sstream>
#include <vector>
#include <min2phase/tools.h>
#include <iostream>
#include <min2phase/min2phase.h>
#include "info.h"
#include "SolverTables.h"
#include "tests.h"
#include "Search.h"
#include "tools_internal.h"

namespace min2phase{ namespace tests{
    const uint8_t N_CUBE_TESTS = 255;

    // Доступ только из тестов к закрытым деталям Search; в публичный API не попадает.
    struct SearchTestAccess {
        static void testPhase1FrontierSnapshot() {
            detail::SolverTables tables{};
            detail::init(tables);
            const std::string solved = "UUUUUUUUURRRRRRRRRFFFFFFFFFDDDDDDDDDLLLLLLLLLBBBBBBBBB";
            Search uninterrupted(tables.info, tables.coordinates);
            Search restored(tables.info, tables.coordinates);
            assert(uninterrupted.verify(solved) == info::NO_ERROR);
            assert(restored.verify(solved) == info::NO_ERROR);
            uninterrupted.initSearch();
            restored.initSearch();

            // Фронтир на узле после U: он остаётся в G1, а продолжение
            // должно восстановить префикс U и найти фазу 2 так же, как оригинал.
            uninterrupted.solLen = 4;
            uninterrupted.probe = 0;
            uninterrupted.probeMax = 10000;
            uninterrupted.probeMin = 0;
            uninterrupted.verbose = 0;
            uninterrupted.length1 = 1;
            uninterrupted.maxDep2 = 2;
            uninterrupted.urfIdx = 0;
            uninterrupted.depth1 = 1;
            uninterrupted.preMoveLen = 0;
            uninterrupted.maxPreMoves = 0;
            uninterrupted.phase1Cubie[0] = uninterrupted.urfCubieCube[0];
            uninterrupted.allowShorter = false;
            uninterrupted.valid1 = 0;
            uninterrupted.move[0] = 0; // U

            CubieCube afterU;
            CubieCube::cornMult(uninterrupted.phase1Cubie[0], tables.coordinates.moveCube[0], afterU);
            CubieCube::edgeMult(uninterrupted.phase1Cubie[0], tables.coordinates.moveCube[0], afterU);
            coords::CoordCube node;
            assert(node.setWithPrun(afterU, 0, tables.coordinates, tables.info));
            uninterrupted.nodeUD[1] = node;

            const uint16_t symmetryMask = static_cast<uint16_t>(uninterrupted.selfSym & 0xffff);
            const detail::Phase1FrontierState state =
                uninterrupted.capturePhase1Frontier(uninterrupted.nodeUD[1], symmetryMask, 0, -1);

            // Проверяем, что копия CoordCube ведёт себя одинаково на всех ходах.
            const coords::CoordCube copiedNode = state.node;
            for (int move = 0; move < info::N_MOVES; ++move) {
                coords::CoordCube a, b;
                const int8_t pa = a.doMovePrun(state.node, static_cast<int8_t>(move), tables.coordinates);
                const int8_t pb = b.doMovePrun(copiedNode, static_cast<int8_t>(move), tables.coordinates);
                assert(pa == pb);
                const int8_t pca = a.doMovePrunConj(state.node, static_cast<int8_t>(move), tables.coordinates);
                const int8_t pcb = b.doMovePrunConj(copiedNode, static_cast<int8_t>(move), tables.coordinates);
                assert(pca == pcb);
            }

            restored.restorePhase1Frontier(state);
            const int8_t uninterruptedCode = uninterrupted.phase1(
                &uninterrupted.nodeUD[1], symmetryMask, 0, -1);
            const int8_t restoredCode = restored.phase1(
                &restored.nodeUD[1], state.symmetryMask, state.remainingDepth, state.lastAxis);
            assert(uninterruptedCode == restoredCode);
            assert(uninterrupted.probe == restored.probe);
            assert(uninterrupted.solution.isFound == restored.solution.isFound);
            assert(uninterrupted.solution.length == restored.solution.length);
            assert(uninterrupted.solution.toString() == restored.solution.toString());
        }

        static void testPhase1FrontierCoverage() {
            detail::SolverTables tables{};
            detail::init(tables);
            Search collector(tables.info, tables.coordinates);
            Search baseline(tables.info, tables.coordinates);
            const int8_t scramble[] = {0, 4, 8}; // U R2 F'
            const std::string facelets = tools::internal::fromScramble(scramble, 3, tables.coordinates);
            assert(collector.verify(facelets) == info::NO_ERROR);
            assert(baseline.verify(facelets) == info::NO_ERROR);
            collector.initSearch();
            baseline.initSearch();

            const int8_t phase1Depth = 4;
            const int8_t frontierDepth = 2;
            const int8_t solutionLimit = 5; // ровно 4 хода первой фазы, вторая фаза — 0
            const int32_t probeLimit = 10000000;
            const int32_t probeMinimum = 10000000; // отключаем раннее завершение после решения

            const auto configure = [&](Search& search) {
                search.solLen = solutionLimit;
                search.probe = 0;
                search.probeMax = probeLimit;
                search.probeMin = probeMinimum;
                search.verbose = 0;
                search.length1 = phase1Depth;
                search.maxDep2 = 0;
                search.urfIdx = 0;
                search.depth1 = phase1Depth;
                search.preMoveLen = 0;
                search.maxPreMoves = 0;
                search.phase1Cubie[0] = search.urfCubieCube[0];
                search.allowShorter = false;
                search.valid1 = 0;
                assert(search.nodeUD[phase1Depth + 1].setWithPrun(
                    search.urfCubieCube[0], phase1Depth, tables.coordinates, tables.info));
            };
            configure(collector);
            configure(baseline);

            std::vector<detail::Phase1FrontierState> frontier;
            collector.frontierCollector_ = &frontier;
            collector.frontierTargetDepth_ = frontierDepth;
            const uint16_t rootSymmetry = static_cast<uint16_t>(collector.selfSym & 0xffff);
            const int8_t collectedCode = collector.phase1(
                &collector.nodeUD[phase1Depth + 1], rootSymmetry, phase1Depth, -1);
            collector.frontierCollector_ = nullptr;
            collector.frontierTargetDepth_ = -1;
            assert(collectedCode == 1);
            assert(frontier.size() > 1);

            // Путь + последняя ось + маска симметрий задают идентичность задачи.
            // Повтор одной и той же задачи означал бы пересечение ветвей фронтира.
            std::set<std::string> uniqueTasks;
            for (const auto& state : frontier) {
                std::ostringstream key;
                for (int i = 0; i < state.pathLength; ++i)
                    key << int(state.pathMoves[i]) << ',';
                key << '/' << int(state.lastAxis) << '/' << state.symmetryMask;
                assert(uniqueTasks.insert(key.str()).second);
            }
            assert(uniqueTasks.size() == frontier.size());

            // Эталонный полный обход выполняется без остановки на фронтире.
            const int8_t baselineCode = baseline.phase1(
                &baseline.nodeUD[phase1Depth + 1], rootSymmetry, phase1Depth, -1);
            assert(baselineCode == 1);
            assert(baseline.probe > 0);

            // Продолжаем каждую задачу в отдельном Search. Так как лимит второй
            // фазы равен нулю, решений быть не может и probe является аддитивным
            // счётчиком листовых переходов — без общего incumbent между задачами.
            // Последовательный диспетчер запускает все поддеревья через один
            // координатор. Счётчик общий, а состояние Search остаётся локальным.
            detail::SolveCoordinator coordinator(probeLimit, probeMinimum);
            int64_t combinedProbes = 0;
            for (const auto& state : frontier) {
                Search worker(tables.info, tables.coordinates);
                assert(worker.verify(facelets) == info::NO_ERROR);
                worker.initSearch();
                worker.restorePhase1Frontier(state);
                worker.coordinator_ = &coordinator;
                const int8_t code = worker.phase1(
                    &worker.nodeUD[state.remainingDepth + 1], state.symmetryMask,
                    state.remainingDepth, state.lastAxis);
                worker.coordinator_ = nullptr;
                assert(code == 1);
                assert(!worker.solution.isFound);
                combinedProbes += worker.probe;
            }
            const auto coordinated = coordinator.snapshot();
            assert(combinedProbes > 0);
            assert(combinedProbes == baseline.probe);
            assert(coordinated.probesStarted == baseline.probe);
            assert(coordinated.activeProbes == 0);
            assert(!coordinated.hasSolution);
            assert(!coordinated.stopRequested);
        }

        static void testPhase1FrontierStateMatrix() {
            detail::SolverTables tables{};
            detail::init(tables);
            const std::string solved = "UUUUUUUUURRRRRRRRRFFFFFFFFFDDDDDDDDDLLLLLLLLLBBBBBBBBB";

            // Проверяем полный перенос состояния для всех шести URF-представлений.
            // В отличие от узкого теста продолжения DFS, здесь отдельно проверяются
            // метаданные предварительных ходов, allowShorter и формат решения.
            for (int urf = 0; urf < info::N_BASIC_MOVES; ++urf) {
                Search source(tables.info, tables.coordinates);
                Search restored(tables.info, tables.coordinates);
                assert(source.verify(solved) == info::NO_ERROR);
                assert(restored.verify(solved) == info::NO_ERROR);
                source.initSearch();
                restored.initSearch();

                source.solLen = 9;
                source.probe = 11 + urf;
                source.probeMax = 101;
                source.probeMin = 17;
                source.verbose = 0;
                source.length1 = 8;
                source.maxDep2 = 3;
                source.urfIdx = static_cast<int8_t>(urf);
                source.preMoveLen = 2;
                source.maxPreMoves = 2;
                source.depth1 = 6;
                source.phase1Cubie[0] = source.urfCubieCube[urf];
                source.preMoves[0] = 0; // U
                source.preMoves[1] = 4; // R2
                source.move[0] = 8;     // F'
                source.move[1] = 1;     // U2
                source.allowShorter = (urf % 2) != 0;
                source.selfSym = 0x123456789abcdefLL + urf;
                source.conjMask = static_cast<int8_t>(urf & 7);
                source.valid1 = 0;
                source.solution.isFound = (urf % 2) != 0;
                source.solution.reset();
                source.solution.setArgs(source.verbose, source.urfIdx, source.depth1);
                source.solution.appendSolMove(0);
                source.solution.appendSolMove(4);

                coords::CoordCube node;
                assert(node.setWithPrun(source.phase1Cubie[0], 1,
                                        tables.coordinates, tables.info));
                source.nodeUD[2] = node;
                const uint16_t symmetryMask = static_cast<uint16_t>(source.selfSym & 0xffff);
                const detail::Phase1FrontierState state =
                    source.capturePhase1Frontier(source.nodeUD[2], symmetryMask, 1, 3);

                restored.restorePhase1Frontier(state);
                assert(restored.depth1 == source.depth1);
                assert(restored.length1 == source.length1);
                assert(restored.maxDep2 == source.maxDep2);
                assert(restored.urfIdx == source.urfIdx);
                assert(restored.preMoveLen == source.preMoveLen);
                assert(restored.maxPreMoves == source.maxPreMoves);
                assert(restored.allowShorter == source.allowShorter);
                assert(restored.selfSym == source.selfSym);
                assert(restored.conjMask == source.conjMask);
                assert(restored.solLen == source.solLen);
                assert(restored.probe == source.probe);
                assert(restored.probeMax == source.probeMax);
                assert(restored.probeMin == source.probeMin);
                assert(restored.verbose == source.verbose);
                assert(restored.preMoves[0] == source.preMoves[0]);
                assert(restored.preMoves[1] == source.preMoves[1]);
                assert(restored.move[0] == source.move[0]);
                assert(restored.move[1] == source.move[1]);
                assert(restored.solution.isFound == source.solution.isFound);
                assert(restored.solution.length == source.solution.length);
                assert(restored.solution.toString() == source.solution.toString());
                assert(restored.nodeUD[2].prun == source.nodeUD[2].prun);

                // Восстановленный снимок должен снова захватываться без потери
                // значимых полей. valid1 намеренно сбрасывается в ноль: CubieCube
                // пересобирается лениво из phase1Base и сохранённого пути.
                const auto roundTrip = restored.capturePhase1Frontier(
                    restored.nodeUD[2], state.symmetryMask,
                    state.remainingDepth, state.lastAxis);
                assert(roundTrip.urfIndex == state.urfIndex);
                assert(roundTrip.preMoveLength == state.preMoveLength);
                assert(roundTrip.maxPreMoves == state.maxPreMoves);
                assert(roundTrip.allowShorter == state.allowShorter);
                assert(roundTrip.selfSym == state.selfSym);
                assert(roundTrip.conjMask == state.conjMask);
                assert(roundTrip.pathLength == state.pathLength);
                assert(roundTrip.pathMoves[0] == state.pathMoves[0]);
                assert(roundTrip.preMoves[0] == state.preMoves[0]);
                assert(roundTrip.preMoves[1] == state.preMoves[1]);
            }
        }

        static void testSolveCoordinatorBudget() {
            // probeMax ограничивает поиск до первого решения.
            detail::SolveCoordinator noBudget(0, 7);
            assert(!noBudget.tryReserveProbe());
            assert(noBudget.snapshot().probesStarted == 0);

            detail::SolveCoordinator beforeSolution(2, 5);
            assert(beforeSolution.tryReserveProbe());
            assert(beforeSolution.tryReserveProbe());
            assert(!beforeSolution.tryReserveProbe());
            beforeSolution.publishSolution(3);
            // После решения применяется probeMin, даже если он больше probeMax.
            assert(beforeSolution.tryReserveProbe());
            assert(beforeSolution.tryReserveProbe());
            assert(beforeSolution.tryReserveProbe());
            assert(!beforeSolution.tryReserveProbe());
            assert(beforeSolution.snapshot().probesStarted == 5);

            detail::SolveCoordinator zeroAfterSolution(10, 0);
            assert(zeroAfterSolution.tryReserveProbe());
            zeroAfterSolution.publishSolution(1);
            assert(!zeroAfterSolution.tryReserveProbe());

            detail::SolveCoordinator explicitStop(10, 10);
            assert(explicitStop.tryReserveProbe());
            explicitStop.requestStop();
            assert(!explicitStop.tryReserveProbe());
            assert(explicitStop.shouldStop());
            assert(explicitStop.snapshot().stopRequested);

            // Одновременные попытки резервирования не могут превысить общий лимит.
            detail::SolveCoordinator concurrentBudget(37, 37);
            std::atomic<int> successfulReservations(0);
            std::vector<std::thread> contenders;
            for (int i = 0; i < 8; ++i) {
                contenders.emplace_back([&]() {
                    for (int attempt = 0; attempt < 100; ++attempt) {
                        if (concurrentBudget.tryReserveProbe())
                            ++successfulReservations;
                    }
                });
            }
            for (auto& contender : contenders)
                contender.join();
            assert(successfulReservations.load() == 37);
            assert(concurrentBudget.snapshot().probesStarted == 37);
            assert(concurrentBudget.snapshot().activeProbes == 37);
            for (int i = 0; i < 37; ++i) concurrentBudget.completeProbe();
            assert(concurrentBudget.snapshot().activeProbes == 0);
            assert(concurrentBudget.snapshot().budgetExhausted);
        }
    };

    void testPhase1FrontierSnapshot() {
        SearchTestAccess::testPhase1FrontierSnapshot();
        SearchTestAccess::testPhase1FrontierCoverage();
        SearchTestAccess::testPhase1FrontierStateMatrix();
        SearchTestAccess::testSolveCoordinatorBudget();
    }

    // Независимые наборы таблиц должны строиться детерминированно и владеть разными данными.
    void testSolverTablesIsolation(){
        std::unique_ptr<detail::SolverTables> first(new detail::SolverTables{});
        std::unique_ptr<detail::SolverTables> second(new detail::SolverTables{});
        detail::init(*first); detail::init(*second);
        assert(first.get() != second.get());
        assert(std::memcmp(&first->info, &second->info, sizeof(info::InfoTables)) == 0);
        assert(std::memcmp(&first->coordinates, &second->coordinates,
                           sizeof(coords::CoordinateTables)) == 0);
    }

    // Публичные экземпляры Solver владеют независимыми снимками таблиц и могут
    // инициализироваться и выполнять поиск без глобального хранилища.
    void testSolverInstances(){
        Solver first;
        Solver second;

        const std::string cube = "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO";
        std::string firstResult, initialAResult, initialBResult, secondResult;
        std::thread initialA([&]() { initialAResult = first.solve(cube, 31, 100000, 0, 0, nullptr); });
        std::thread initialB([&]() { initialBResult = first.solve(cube, 31, 100000, 0, 0, nullptr); });
        initialA.join();
        initialB.join();
        firstResult = initialAResult;
        secondResult = second.solve(cube, 31, 100000, 0, 0, nullptr);
        assert(!firstResult.empty());
        assert(initialBResult == firstResult);
        assert(firstResult == secondResult);

        // Параллельные вызовы совместно используют только неизменяемые таблицы;
        // состояние Search принадлежит отдельному вызову.
        std::string concurrentA, concurrentB;
        std::thread a([&]() { concurrentA = first.solve(cube, 31, 100000, 0, 0, nullptr); });
        std::thread b([&]() { concurrentB = second.solve(cube, 31, 100000, 0, 0, nullptr); });
        a.join();
        b.join();
        assert(concurrentA == firstResult);
        assert(concurrentB == secondResult);
    }

    // Работа с кэшем относится к экземпляру Solver и не публикует частично загруженные данные.
    void testSolverCache(){
        Solver solver;
        const std::string cube = "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO";
        const std::string expected = solver.solve(cube, 31, 100000, 0, 0, nullptr);
        const std::string validCache = "min2phase-stage3c-valid-cache.tmp";
        const std::string invalidCache = "min2phase-stage3c-invalid-cache.tmp";
        assert(solver.writeFile(validCache));
        assert(solver.loadFile(validCache));
        std::string concurrentResult;
        std::thread search([&]() { concurrentResult = solver.solve(cube, 31, 100000, 0, 0, nullptr); });
        assert(solver.loadFile(validCache));
        search.join();
        assert(concurrentResult == expected);
        { std::ofstream out(invalidCache.c_str(), std::ios::binary | std::ios::out); out << "truncated"; }
        assert(!solver.loadFile(invalidCache));
        assert(solver.solve(cube, 31, 100000, 0, 0, nullptr) == expected);

        const std::string corruptCache = "min2phase-stage4-corrupt-cache.tmp";
        { std::ifstream in(validCache.c_str(), std::ios::binary);
          std::ofstream out(corruptCache.c_str(), std::ios::binary | std::ios::out);
          out << in.rdbuf(); }
        { std::fstream file(corruptCache.c_str(), std::ios::binary | std::ios::in | std::ios::out);
          file.seekg(40); char byte = 0; file.read(&byte, 1); byte ^= 0x5a;
          file.seekp(40); file.write(&byte, 1); }
        assert(!solver.loadFile(corruptCache));
        assert(solver.solve(cube, 31, 100000, 0, 0, nullptr) == expected);

        const std::string trailingCache = "min2phase-stage4-trailing-cache.tmp";
        { std::ifstream in(validCache.c_str(), std::ios::binary);
          std::ofstream out(trailingCache.c_str(), std::ios::binary | std::ios::out);
          out << in.rdbuf(); out.put('x'); }
        assert(!solver.loadFile(trailingCache));
        assert(solver.solve(cube, 31, 100000, 0, 0, nullptr) == expected);

        std::remove(validCache.c_str()); std::remove(invalidCache.c_str());
        std::remove(corruptCache.c_str()); std::remove(trailingCache.c_str());
    }

    // Жизненный цикл Solver: перемещение передаёт владение; параллельные init/load/solve
    // могут публиковать новые снимки, не инвалидируя снимки, используемые текущим поиском.
    void testSolverLifecycleConcurrency(){
        const std::string cube = "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO";
        const std::string cache = "min2phase-stage5-lifecycle-cache.tmp";

        Solver original;
        const std::string baseline = original.solve(cube, 31, 100000, 0, 0, nullptr);
        assert(!baseline.empty());
        assert(original.writeFile(cache));

        Solver moved(std::move(original));
        assert(moved.solve(cube, 31, 100000, 0, 0, nullptr) == baseline);
        bool movedFromThrows = false;
        try { original.init(); } catch (const std::logic_error&) { movedFromThrows = true; }
        assert(movedFromThrows);

        Solver destination;
        destination.init();
        destination = std::move(moved);
        assert(destination.solve(cube, 31, 100000, 0, 0, nullptr) == baseline);
        movedFromThrows = false;
        try { (void)moved.solve(cube, 31, 100000, 0, 0, nullptr); }
        catch (const std::logic_error&) { movedFromThrows = true; }
        assert(movedFromThrows);

        // Проверяет все поддерживаемые параллельные операции над одним экземпляром.
        std::string solveA, solveB, solveC;
        bool loadA = false, loadB = false;
        std::thread initializer([&]() { for (int i = 0; i < 3; ++i) destination.init(); });
        std::thread loaderA([&]() { loadA = destination.loadFile(cache); });
        std::thread loaderB([&]() { loadB = destination.loadFile(cache); });
        std::thread searchA([&]() { solveA = destination.solve(cube, 31, 100000, 0, 0, nullptr); });
        std::thread searchB([&]() { solveB = destination.solve(cube, 31, 100000, 0, 0, nullptr); });
        std::thread searchC([&]() { solveC = destination.solve(cube, 31, 100000, 0, 0, nullptr); });
        initializer.join(); loaderA.join(); loaderB.join();
        searchA.join(); searchB.join(); searchC.join();
        assert(loadA && loadB);
        assert(solveA == baseline && solveB == baseline && solveC == baseline);

        // Два независимых внутренних OpenMP-поиска могут одновременно
        // использовать один immutable snapshot таблиц одного Solver.
        const std::string parallelCube = destination.fromScramble(
            "R U R' U' F2 D L2 B U2 R2 F' D2 L U' B2");
        std::string parallelA, parallelB;
        std::thread parallelSearchA([&]() {
            parallelA = destination.solveParallel(parallelCube, 31, 100000, 0,
                min2phase::INVERSE_SOLUTION, 2, nullptr);
        });
        std::thread parallelSearchB([&]() {
            parallelB = destination.solveParallel(parallelCube, 31, 100000, 0,
                min2phase::INVERSE_SOLUTION, 2, nullptr);
        });
        parallelSearchA.join();
        parallelSearchB.join();
        assert(destination.fromScramble(parallelA) == parallelCube);
        assert(destination.fromScramble(parallelB) == parallelCube);

        assert(destination.solve(cube, 31, 100000, 0, 0, nullptr) == baseline);
        std::remove(cache.c_str());
    }

    // Вспомогательные алгоритмы работают с явно переданным набором таблиц.
    void testToolsExplicitContext(){
        detail::SolverTables tables{};
        detail::init(tables);
        const std::string valid = "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO";
        assert(tools::internal::verify(valid, tables.info, tables.coordinates) == info::NO_ERROR);
        const std::string generated = tools::internal::randomCube();
        assert(tools::internal::verify(generated, tables.info, tables.coordinates) == info::NO_ERROR);
        const int8_t scramble[] = {0, 4, 8, 9, 13, 17};
        const std::string fromMoves = tools::internal::fromScramble(scramble, 6, tables.coordinates);
        assert(tools::internal::verify(fromMoves, tables.info, tables.coordinates) == info::NO_ERROR);
        Solver publicSolver;
        const std::string publicFromMoves = tools::fromScramble(publicSolver, "U R2 F' D L2 B'");
        assert(tools::verify(publicSolver, publicFromMoves) == info::NO_ERROR);
    }

    // Проверяет обработку некорректных входных данных.
    void testInput(const Solver& solver){
        //YYWOYYGBO GGOOBRWBG RRYOOWWRR OWBOWWBYR RGYWGYYBB GRBGRGWBO
        assert(tools::verify(solver, "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO") == info::NO_ERROR);

        //YYWOYYGBO GGOOBRWBG RRYOOWWRR OWBOWWBYR RGYWGYYBB GRBGRGWB
        assert(tools::verify(solver, "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWB") == info::MALFORMED_STRING);

        //YYWOYGGBO GYOOBRWBG RRYOOWWRR OWBOWWBYR RGYWGYYBB GRBGRGWBO
        assert(tools::verify(solver, "YYWOYGGBOGYOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO") == info::FLIPPED_EDGE);

        //YYWOYYGBG YGOOBRWBG RROOOWWRR OWBOWWBYR RGYWGYYBB GRBGRGWBO
        assert(tools::verify(solver, "YYWOYYGBGYGOOBRWBGRROOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO") == info::TWISTED_CORNER);

        for(uint8_t i = 0; i < N_CUBE_TESTS; i++)
            assert(tools::verify(solver, tools::randomCube()) == info::NO_ERROR);
    }

    // Проверяет ошибки поиска через публичный интерфейс экземпляра Solver.
    void testSearchError(const Solver& solver){
        const std::string cube = "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO";
        assert(solver.solve(cube, 31, 0, 0, 0, nullptr) == std::to_string(info::PROBE_LIMIT));
        assert(solver.solve(cube, 1, 100000, 0, 0, nullptr) == std::to_string(info::SHORT_DEPTH));
        assert(solver.solveParallel(cube, 31, 0, 0, 0, 4, nullptr) == std::to_string(info::PROBE_LIMIT));
    }

    // Проверяет работу решателя.
    void testSearch(const Solver& solver){
        detail::SolverTables tables{};
        detail::init(tables);
        std::string cube;
        for(uint8_t i = 0; i < N_CUBE_TESTS; i++){
            cube = tools::randomCube();
            Search search(tables.info, tables.coordinates);
            assert(solver.fromScramble(search.solve(cube, 31, 100000, 0, min2phase::INVERSE_SOLUTION, nullptr)) == cube);
        }

        // Параллельный поиск решает тот же куб; строки решений могут отличаться,
        // поэтому проверяем фактическое преобразование состояния, а не текстовое равенство.
        const std::string parallelCube = solver.fromScramble("R U R' U' F2 D L2 B U2 R2 F' D2 L U' B2");
        const std::string sequential = solver.solve(parallelCube, 31, 100000, 0,
                                                     min2phase::INVERSE_SOLUTION, nullptr);
        const int threadCounts[] = {0, 1, 2, 4, 6};
        for (int threads : threadCounts) {
            const std::string parallel = solver.solveParallel(parallelCube, 31, 100000, 0,
                                                              min2phase::INVERSE_SOLUTION, threads, nullptr);
            assert(!parallel.empty());
            assert(solver.fromScramble(parallel) == parallelCube);
        }
        assert(!sequential.empty());
        assert(solver.fromScramble(sequential) == parallelCube);

        // Несколько разных состояний проверяют, что параллельная ветвь не
        // зависит от конкретного URF-представления или порядка завершения задач.
        for (int i = 0; i < 12; ++i) {
            const std::string randomState = tools::randomCube();
            uint8_t usedMoves = 0;
            const std::string parallel = solver.solveParallel(randomState, 31, 100000, 0,
                min2phase::INVERSE_SOLUTION, 4, &usedMoves);
            assert(!parallel.empty());
            assert(usedMoves > 0 && usedMoves <= 31);
            assert(solver.fromScramble(parallel) == randomState);
        }
    }

}   }
