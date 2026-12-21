/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#include <min2phase/min2phase.h>
#include "Search.h"
#include <stdexcept>
#include <mutex>
#include <vector>
#ifdef _OPENMP
#include <omp.h>
#endif

// Настраивает контекст поиска для решения заданного состояния.
std::string min2phase::Search::solve(const std::string &facelets, int8_t maxDepth, int32_t probeMax, int32_t probeMin,
                                     int8_t verbose, uint8_t *movesUsed) {
    int8_t error = verify(facelets);

        if (error != 0)
        return std::to_string((int32_t)error);

    MIN2PHASE_OUTPUT("String integrity check done.")

    this->movesUsed = movesUsed;
    this->solLen = maxDepth+1;
    this->probe = 0;
    this->probeMax = probeMax;
    this->probeMin = probeMin;
    this->verbose = verbose;

    initSearch();

    MIN2PHASE_OUTPUT("Search initialized.")

    return  (verbose & OPTIMAL_SOLUTION) == 0 ? search() : searchOpt();
}

// Параллельный вариант разделяет только независимые поддеревья первой фазы.
// При сборке без OpenMP сохраняется полностью последовательное поведение.
std::string min2phase::Search::solveParallel(const std::string& facelets, int8_t maxDepth,
                                              int32_t probeMax, int32_t probeMin,
                                              int8_t verbose, int32_t threads,
                                              uint8_t* movesUsed) {
#ifndef _OPENMP
    (void)threads;
    return solve(facelets, maxDepth, probeMax, probeMin, verbose, movesUsed);
#else
    const int8_t error = verify(facelets);
    if (error != 0) return std::to_string(static_cast<int32_t>(error));

    this->movesUsed = movesUsed;
    this->solLen = maxDepth + 1;
    this->probe = 0;
    this->probeMax = probeMax;
    this->probeMin = probeMin;
    this->verbose = verbose;
    initSearch();

    // Оптимальный режим имеет собственный глобальный обход и пока остаётся
    // последовательным: его нельзя корректно разбить тем же фронтиром.
    if ((verbose & OPTIMAL_SOLUTION) != 0)
        return searchOpt();

    return parallelSearch(threads);
#endif
}


int8_t min2phase::Search::verify(const std::string& facelets) {
    char centers[info::FACES];
    int8_t cube [info::N_PLATES];
    int32_t count = 0x000000;
    int8_t i, j;
    bool notQuit;

    if(facelets.length() != info::N_PLATES)
        return info::MALFORMED_STRING;

    centers[0] = facelets[info::U5];
    centers[1] = facelets[info::R5];
    centers[2] = facelets[info::F5];
    centers[3] = facelets[info::D5];
    centers[4] = facelets[info::L5];
    centers[5] = facelets[info::B5];


    for (i = 0; i < info::N_PLATES; i++) {
        cube[i] = -1;
        notQuit = true;

        for(j = 0; notQuit && j < info::FACES; j++){
            if(centers[j] == facelets[i]){
                notQuit = false;
                cube[i] = j;
            }
        }

        if (cube[i] == -1)
            return info::MALFORMED_STRING;

        count += 1 << (cube[i] << 2);
    }

    if (count != 0x999999)
        return info::MALFORMED_STRING;

    CubieCube::toCubieCube(cube, solveCube);

    MIN2PHASE_OUTPUT("Solving a cube.")

    return solveCube.check();
}

void min2phase::Search::initSearch() {
    int8_t i;
    selfSym = solveCube.selfSym(coordinateTables_);
    conjMask |= (selfSym >> 16 & 0xffff) != 0 ? 0x12 : 0;
    conjMask |= (selfSym >> 32 & 0xffff) != 0 ? 0x24 : 0;
    conjMask |= (selfSym >> 48 & 0xffff) != 0 ? 0x38 : 0;
    selfSym &= 0xffffffffffffL;
    maxPreMoves = conjMask > 7 ? 0 : MAX_PRE_MOVES;

    for (i = 0; i < info::N_BASIC_MOVES; i++) {
        urfCubieCube[i].copy(solveCube);
        urfCoordCube[i].setWithPrun(urfCubieCube[i], 20, coordinateTables_, infoTables_);
        solveCube.URFConjugate(coordinateTables_);

        if (i%3 == 2)
            solveCube.inv();
    }
}

min2phase::detail::Phase1FrontierState min2phase::Search::capturePhase1Frontier(
        const coords::CoordCube& node, uint16_t ssym, int8_t maxl, int8_t lm) const {
    detail::Phase1FrontierState state;
    const int pathLength = int(depth1) - int(maxl);
    if (pathLength < 0 || pathLength > info::MAX_LENGTH ||
        preMoveLen < 0 || preMoveLen > MAX_PRE_MOVES) {
        throw std::logic_error("Invalid phase-1 frontier state");
    }

    state.node = node;
    state.symmetryMask = ssym;
    state.remainingDepth = maxl;
    state.lastAxis = lm;
    state.phase1Depth = depth1;
    state.length1 = length1;
    state.maxPhase2Depth = maxDep2;
    state.urfIndex = urfIdx;
    state.preMoveLength = preMoveLen;
    state.maxPreMoves = maxPreMoves;
    state.pathLength = static_cast<int8_t>(pathLength);
    state.phase1Base = phase1Cubie[0];
    for (int i = 0; i < pathLength; ++i) state.pathMoves[i] = move[i];
    for (int i = 0; i < preMoveLen; ++i) state.preMoves[i] = preMoves[i];
    state.allowShorter = allowShorter;
    state.selfSym = selfSym;
    state.conjMask = conjMask;
    state.solutionLimit = solLen;
    state.probe = probe;
    state.probeMax = probeMax;
    state.probeMin = probeMin;
    state.verbose = verbose;
    state.solution = solution;
    return state;
}

void min2phase::Search::restorePhase1Frontier(const min2phase::detail::Phase1FrontierState& state) {
    if (state.remainingDepth < 0 || state.remainingDepth >= MAX_PRE_MOVES ||
        state.phase1Depth < state.remainingDepth || state.phase1Depth > info::MAX_LENGTH ||
        state.pathLength != state.phase1Depth - state.remainingDepth ||
        state.pathLength > info::MAX_LENGTH || state.preMoveLength < 0 ||
        state.preMoveLength > MAX_PRE_MOVES || state.maxPreMoves < state.preMoveLength ||
        state.maxPreMoves > MAX_PRE_MOVES || state.urfIndex < 0 ||
        state.urfIndex >= info::N_BASIC_MOVES) {
        throw std::logic_error("Invalid phase-1 frontier snapshot");
    }
    for (int i = 0; i < state.pathLength; ++i) {
        if (state.pathMoves[i] < 0 || state.pathMoves[i] >= info::N_MOVES)
            throw std::logic_error("Invalid move in phase-1 frontier snapshot");
    }
    for (int i = 0; i < state.preMoveLength; ++i) {
        if (state.preMoves[i] < 0 || state.preMoves[i] >= info::N_MOVES)
            throw std::logic_error("Invalid pre-move in phase-1 frontier snapshot");
    }

    depth1 = state.phase1Depth;
    length1 = state.length1;
    maxDep2 = state.maxPhase2Depth;
    urfIdx = state.urfIndex;
    preMoveLen = state.preMoveLength;
    maxPreMoves = state.maxPreMoves;
    allowShorter = state.allowShorter;
    selfSym = state.selfSym;
    conjMask = state.conjMask;
    solLen = state.solutionLimit;
    probe = state.probe;
    probeMax = state.probeMax;
    probeMin = state.probeMin;
    verbose = state.verbose;
    movesUsed = nullptr; // worker не владеет указателем вызывающей стороны
    phase1Cubie[0] = state.phase1Base;
    for (int i = 0; i < state.pathLength; ++i) move[i] = state.pathMoves[i];
    for (int i = 0; i < state.preMoveLength; ++i) preMoves[i] = state.preMoves[i];
    valid1 = 0; // кэш CubieCube будет восстановлен лениво из базы и префикса
    solution = state.solution;
    nodeUD[state.remainingDepth + 1] = state.node;
}

std::string min2phase::Search::search() {
    // Внешний цикл перебирает допустимую длину первой фазы. Для каждой такой
    // длины оставшаяся часть общего бюджета отводится второй фазе. Поиск
    // выполняется для нескольких эквивалентных URF-представлений входного кубика.

    for (length1 = 0; length1 < solLen; length1++) {
        maxDep2 = std::min((int32_t)info::P1_LENGTH, int32_t(solLen - length1 - 1));

        for (urfIdx =  0; urfIdx < info::N_BASIC_MOVES; urfIdx++) {

            if ((conjMask & 1 << urfIdx) != 0)
                continue;

            if (phase1PreMoves(maxPreMoves, -30, &urfCubieCube[urfIdx], (int32_t)(selfSym & 0xffff)) == 0){
                if(!solution.isFound)
                    return std::to_string(info::PROBE_LIMIT);

                if(movesUsed != nullptr)
                    *movesUsed = solLen;

                return solution.toString();
            }
        }
    }

    if(!solution.isFound)
        return std::to_string(info::SHORT_DEPTH);

    if(movesUsed != nullptr)
        *movesUsed = solLen;

    return solution.toString();
}

std::string min2phase::Search::parallelSearch(int32_t threads) {
#ifndef _OPENMP
    (void)threads;
    return search();
#else
    detail::SolveCoordinator coordinator(probeMax, probeMin);
    CubieCube::OutputFormat bestSolution;
    std::string bestText;
    std::mutex resultMutex;

    int requestedThreads = threads;
    if (requestedThreads <= 0) requestedThreads = omp_get_max_threads();
    if (requestedThreads < 1) requestedThreads = 1;
    int availableUrfs = 0;
    for (int urf = 0; urf < info::N_BASIC_MOVES; ++urf)
        if ((conjMask & (1 << urf)) == 0) ++availableUrfs;
    requestedThreads = std::min(requestedThreads, std::max(1, availableUrfs));

    // Один поток не должен создавать OpenMP-команду и координатор: используем
    // исходный последовательный путь без дополнительных синхронизаций.
    if (requestedThreads <= 1)
        return search();

    // Диспетчер сохраняет внешний порядок глубин. Внутри одной глубины
    // независимые URF-представления становятся OpenMP-задачами. Это даёт до
    // шести крупных поддеревьев без предварительного материализования огромного
    // фронтира всех pre-move комбинаций.
    for (length1 = 0; length1 < solLen; ++length1) {
        if (coordinator.shouldStop()) break;

        const CubieCube::OutputFormat incumbent = bestSolution;
        const int8_t currentLimit = incumbent.isFound ? incumbent.length : solLen;
        if (length1 >= currentLimit) break;

        const int8_t phase2Limit = static_cast<int8_t>(std::min(
            static_cast<int32_t>(info::P1_LENGTH),
            static_cast<int32_t>(currentLimit - length1 - 1)));
        const uint16_t rootSymmetry = static_cast<uint16_t>(selfSym & 0xffff);

#pragma omp parallel for schedule(dynamic, 1) num_threads(requestedThreads)
        for (int urf = 0; urf < info::N_BASIC_MOVES; ++urf) {
            if ((conjMask & (1 << urf)) != 0 || coordinator.shouldStop() ||
                !coordinator.shouldExploreLength(length1))
                continue;

            Search worker(infoTables_, coordinateTables_);
            worker.movesUsed = nullptr;
            worker.solLen = currentLimit;
            worker.probe = 0;
            worker.probeMax = probeMax;
            worker.probeMin = probeMin;
            worker.verbose = verbose;
            worker.length1 = length1;
            worker.maxDep2 = phase2Limit;
            worker.urfIdx = static_cast<int8_t>(urf);
            worker.preMoveLen = 0;
            worker.maxPreMoves = maxPreMoves;
            worker.selfSym = selfSym;
            worker.conjMask = conjMask;
            worker.valid1 = 0;
            worker.allowShorter = false;
            // phase1PreMoves() рекурсивно меняет phase1Cubie[0], поэтому
            // исходный URF-куб должен жить отдельно от рабочего буфера.
            worker.urfCubieCube[urf] = urfCubieCube[urf];
            worker.solution = incumbent;
            worker.coordinator_ = &coordinator;

            (void)worker.phase1PreMoves(worker.maxPreMoves, -30,
                                        &worker.urfCubieCube[urf], rootSymmetry);
            worker.coordinator_ = nullptr;

            if (worker.solution.isFound) {
                const std::string candidateText = worker.solution.toString();
                std::lock_guard<std::mutex> lock(resultMutex);
                if (!bestSolution.isFound || worker.solution.length < bestSolution.length ||
                    (worker.solution.length == bestSolution.length && candidateText < bestText)) {
                    bestSolution = worker.solution;
                    bestText = candidateText;
                }
            }
        }

        if (coordinator.shouldStop()) break;
    }

    if (bestSolution.isFound) {
        if (movesUsed != nullptr) *movesUsed = static_cast<uint8_t>(bestSolution.length);
        return bestText;
    }

    const detail::SolveCoordinator::Snapshot state = coordinator.snapshot();
    return state.budgetExhausted || state.stopRequested
        ? std::to_string(info::PROBE_LIMIT)
        : std::to_string(info::SHORT_DEPTH);
#endif
}

int8_t min2phase::Search::phase1PreMoves(int8_t maxl, int8_t lm, CubieCube* cc, uint16_t ssym) {
    // Дополнительные предварительные ходы используются для симметрий и
    // канонизации порядка поиска. После их выбора запускается обычный DFS
    // первой фазы с оставшейся глубиной depth1.
    int8_t m, ret;
    int32_t skipMoves;

    const uint64_t VAL = UINT64_C(0x36FB7);

#if MIN2PHASE_DEBUG > 1
    MIN2PHASE_OUTPUT("Phase 1 pre moves.")
#endif

    preMoveLen = maxPreMoves-maxl;

    if (preMoveLen == 0 || ((VAL >> (lm+32)) & 1) == 0) {
        depth1 = length1-preMoveLen;
        phase1Cubie[0] = *cc;
        allowShorter = depth1 == MIN_P1LENGTH_PRE && preMoveLen != 0;

        const int8_t previousFrontierTarget = frontierTargetDepth_;
        if (frontierCollector_ != nullptr)
            frontierTargetDepth_ = std::max<int8_t>(0, static_cast<int8_t>(depth1 - 3));
        const bool nodeReady = nodeUD[depth1+1].setWithPrun(*cc, depth1, coordinateTables_, infoTables_);
        const int8_t phase1Result = nodeReady ? phase1(&nodeUD[depth1+1], ssym, depth1, -1) : 1;
        frontierTargetDepth_ = previousFrontierTarget;
        if (nodeReady && phase1Result == 0)
            return 0;
    }

    if (maxl == 0 || preMoveLen+MIN_P1LENGTH_PRE >= length1)
        return 1;

    if (maxl == 1 || preMoveLen+1+MIN_P1LENGTH_PRE >= length1)
        skipMoves = VAL;
    else
        skipMoves = 0;

    lm = lm / 3 * 3;

    for (m = 0; m < info::P2_LENGTH; m++) {
        if (m == lm || m == lm - 9 || m == lm + 9) {
            m += 2;
            continue;
        }

        if ((skipMoves & 1 << m) != 0)
            continue;

        CubieCube::cornMult(coordinateTables_.moveCube[m], *cc, preMoveCubes[maxl]);
        CubieCube::edgeMult(coordinateTables_.moveCube[m], *cc, preMoveCubes[maxl]);
        preMoves[maxPreMoves - maxl] = m;
        ret = phase1PreMoves(maxl - 1, m, &preMoveCubes[maxl], ssym & (int32_t) coordinateTables_.moveCubeSym[m]);

        if (ret == 0)
            return 0;
    }

    return 1;
}

int8_t min2phase::Search::phase1(coords::CoordCube* node, uint16_t ssym, int8_t maxl, int8_t lm) {
    // При построении фронтира останавливаем каждую ветвь на одной и той же
    // остаточной глубине. В обычном поиске сборщик равен nullptr.
    if (frontierCollector_ != nullptr &&
        (maxl == frontierTargetDepth_ || (node->prun == 0 && maxl < 5))) {
        frontierCollector_->push_back(capturePhase1Frontier(*node, ssym, maxl, lm));
        return 1;
    }
    if (coordinator_ != nullptr &&
        (coordinator_->shouldStop() || !coordinator_->shouldExploreLength(length1)))
        return 0;

    // Первая фаза ищет путь в подгруппу G1: Flip = 0, Twist = 0 и UDSlice
    // находится в целевом положении. node->prun — нижняя оценка оставшегося
    // расстояния; если она больше доступной глубины, ветвь заведомо бесперспективна.
    int8_t ret, axis, m, power, prun;

#if MIN2PHASE_DEBUG > 1
    MIN2PHASE_OUTPUT("Phase 1.")
#endif

    if (node->prun == 0 && maxl < 5) {
        if (allowShorter || maxl == 0) {
            depth1 -= maxl;
            ret = initPhase2Pre();
            depth1 += maxl;
            return ret;
        }else
            return 1;
    }

    for (axis = 0; axis < info::P2_LENGTH; axis += 3) {
        if (axis == lm || axis == lm - 9)
            continue;

        for (power = 0; power < 3; power++) {
            m = axis + power;

            prun = nodeUD[maxl].doMovePrun(*node, m, coordinateTables_);

            if (prun > maxl)
                break;
            else if (prun == maxl)
                continue;

            prun = nodeUD[maxl].doMovePrunConj(*node, m, coordinateTables_);
            if (prun > maxl)
                break;
            else if (prun == maxl)
                continue;

            move[depth1 - maxl] = m;
            valid1 = std::min(valid1, int8_t(depth1 - maxl));
            ret = phase1(&nodeUD[maxl], ssym & (int32_t) coordinateTables_.moveCubeSym[m], maxl - 1, axis);

            if (ret == 0)
                return 0;
            else if (ret >= 2)
                break;
        }
    }

    return 1;
}

int8_t min2phase::Search::initPhase2Pre() {
    // На границе фаз восстанавливается полное состояние CubieCube и вычисляются
    // координаты второй фазы. Преобразования с симметриями позволяют проверить
    // канонические варианты перехода, не повторяя полный пересчёт состояния.
    uint16_t p2corn, p2edge, edgei, corni;
    int8_t  p2csym, p2esym, p2mid, lastMove, lastPre, p2switchMax, p2switchMask;
    int8_t p2switch, ret;
    int8_t i, m;

#if MIN2PHASE_DEBUG > 1
    MIN2PHASE_OUTPUT("Init phase 2.")
#endif

    if (coordinator_ != nullptr) {
        const int32_t bestLength = coordinator_->bestLength();
        if (bestLength <= length1)
            return 0;
        maxDep2 = std::min(maxDep2, static_cast<int8_t>(bestLength - length1 - 1));
        if (maxDep2 < 0 || !coordinator_->tryReserveProbe())
            return 0;
    } else if (probe >= (!solution.isFound ? probeMax : probeMin)) {
        return 0;
    }
    ++probe;

    for (i = valid1; i < depth1; i++) {
        CubieCube::cornMult(phase1Cubie[i], coordinateTables_.moveCube[move[i]], phase1Cubie[i + 1]);
        CubieCube::edgeMult(phase1Cubie[i], coordinateTables_.moveCube[move[i]], phase1Cubie[i + 1]);
    }

    valid1 = depth1;

    p2corn = phase1Cubie[depth1].getCPermSym(coordinateTables_);
    p2csym = p2corn & 0xf;
    p2corn >>= 4;

    p2edge = phase1Cubie[depth1].getEPermSym(coordinateTables_);
    p2esym = p2edge & 0xf;
    p2edge >>= 4;

    p2mid = phase1Cubie[depth1].getMPerm();
    edgei = coords::getPermSymInv(coordinateTables_, p2edge, p2esym, false);
    corni = coords::getPermSymInv(coordinateTables_, p2corn, p2csym, true);

    lastMove = depth1 == 0 ? -1 : move[depth1 - 1];
    lastPre = preMoveLen == 0 ? -1 : preMoves[preMoveLen - 1];

    ret = 0;
    p2switchMax = (preMoveLen == 0 ? 1 : 2) * (depth1 == 0 ? 1 : 2);
    p2switchMask = (1 << p2switchMax)-1;

    for (p2switch = 0; p2switch < p2switchMax; p2switch++) {

        if ((p2switchMask >> p2switch & 1) != 0) {
            p2switchMask &= ~(1 << p2switch);
            ret = initPhase2(p2corn, p2csym, p2edge, p2esym, p2mid, edgei, corni);

            if (ret == 0 || ret > 2)
                break;
            else if (ret == 2)
                p2switchMask &= 0x4 << p2switch;
        }

        if (p2switchMask == 0)
            break;

        if ((p2switch & 1) == 0 && depth1 > 0) {
            m = infoTables_.std2ud[lastMove / 3 * 3 + 1];
            move[depth1 - 1] = info::ud2std[m] * 2 - move[depth1 - 1];

            p2mid = coordinateTables_.MPermMove[p2mid][m];
            p2corn = coordinateTables_.CPermMove[p2corn][coordinateTables_.SymMoveUD[p2csym][m]];
            p2csym = coordinateTables_.SymMult[p2corn & 0xf][p2csym];
            p2corn >>= 4;
            p2edge = coordinateTables_.EPermMove[p2edge][coordinateTables_.SymMoveUD[p2esym][m]];
            p2esym = coordinateTables_.SymMult[p2edge & 0xf][p2esym];
            p2edge >>= 4;
            corni = coords::getPermSymInv(coordinateTables_, p2corn, p2csym, true);
            edgei = coords::getPermSymInv(coordinateTables_, p2edge, p2esym, false);

        } else if (preMoveLen > 0) {
            m = infoTables_.std2ud[lastPre / 3 * 3 + 1];
            preMoves[preMoveLen - 1] = info::ud2std[m] * 2 - preMoves[preMoveLen - 1];

            p2mid = coordinateTables_.MPermInv[coordinateTables_.MPermMove[coordinateTables_.MPermInv[p2mid]][m]];
            p2corn = coordinateTables_.CPermMove[corni >> 4][coordinateTables_.SymMoveUD[corni & 0xf][m]];
            corni = p2corn & ~0xf | coordinateTables_.SymMult[p2corn & 0xf][corni & 0xf];
            p2corn = coords::getPermSymInv(coordinateTables_, corni >> 4, corni & 0xf, true);
            p2csym = p2corn & 0xf;
            p2corn >>= 4;
            p2edge = coordinateTables_.EPermMove[edgei >> 4][coordinateTables_.SymMoveUD[edgei & 0xf][m]];
            edgei = p2edge & ~0xf | coordinateTables_.SymMult[p2edge & 0xf][edgei & 0xf];
            p2edge = coords::getPermSymInv(coordinateTables_, edgei >> 4, edgei & 0xf, false);
            p2esym = p2edge & 0xf;
            p2edge >>= 4;
        }
    }

    if (depth1 > 0)
        move[depth1 - 1] = lastMove;

    if (preMoveLen > 0)
        preMoves[preMoveLen - 1] = lastPre;

    if (coordinator_ != nullptr)
        coordinator_->completeProbe();

    return ret == 0 ? 0 : 2;
}

int8_t min2phase::Search::initPhase2(uint16_t p2corn, int8_t p2csym, uint16_t p2edge, int8_t p2esym, int8_t p2mid, uint16_t edgei, uint16_t corni) {
    // Начальная нижняя оценка второй фазы — максимум нескольких оценок,
    // полученных из разных пар координат. Максимум допустим, потому что каждая
    // таблица отдельно задаёт нижнюю границу числа оставшихся ходов.
    int8_t prun, depth2, i;
    int8_t ret;

#if MIN2PHASE_DEBUG > 1
    MIN2PHASE_OUTPUT("Init phase 2.")
#endif

    prun = std::max(
            coords::getPruning(coordinateTables_.EPermCCombPPrun,
                               (edgei >> 4) * info::N_COMB + coordinateTables_.CCombPConj[coordinateTables_.Perm2CombP[corni >> 4] & 0xff][coordinateTables_.SymMultInv[edgei & 0xf][corni & 0xf]]),
            std::max(
                    coords::getPruning(coordinateTables_.EPermCCombPPrun,
                                       p2edge * info::N_COMB + coordinateTables_.CCombPConj[coordinateTables_.Perm2CombP[p2corn] & 0xff][coordinateTables_.SymMultInv[p2esym][p2csym]]),
                    coords::getPruning(coordinateTables_.MCPermPrun,
                                       p2corn * info::N_MPERM + coordinateTables_.MPermConj[p2mid][p2csym])));

    if (prun > maxDep2)
        return prun - maxDep2;

    for (depth2 = maxDep2; depth2 >= prun; depth2--) {
        ret = phase2(p2edge, p2esym, p2corn, p2csym, p2mid, depth2, depth1, 10);

        if (ret < 0)
            break;

        depth2 -= ret;
        solLen = 0;

        solution.isFound = true;
        solution.reset();
        solution.setArgs(verbose, urfIdx, depth1);

        for (i = 0; i < depth1 + depth2; i++)
            solution.appendSolMove(move[i]);

        for (i = preMoveLen - 1; i >= 0; i--)
            solution.appendSolMove(preMoves[i]);

        solLen = solution.length;
        if (coordinator_ != nullptr)
            coordinator_->publishSolution(solLen);
    }

    if (depth2 != maxDep2) {
        maxDep2 = std::min(int8_t (info::P2_LENGTH), int8_t (solLen - length1 - 1));
        return coordinator_ != nullptr ? (coordinator_->shouldStop() ? 0 : 1)
                                       : (probe >= probeMin ? 0 : 1);
    }

    return 1;
}

int8_t min2phase::Search::phase2(uint16_t edge, int8_t esym, uint16_t corn, int8_t csym, int8_t mid, int8_t maxl, int8_t depth, int8_t lm) {
    // Вторая фаза работает внутри G1 и использует только 10 допустимых ходов.
    // Цель достигнута, когда перестановки углов, рёбер и среднего слоя равны нулю.
    // На каждом шаге таблицы отсечения проверяют, можно ли уложиться в maxl.
    uint16_t cornx, edgex, edgei, corni;
    int8_t midx, csymx, prun;
    int16_t moveMask;
    int8_t m, ret;

#if MIN2PHASE_DEBUG > 1
    MIN2PHASE_OUTPUT("Phase 2.")
#endif

    if (edge == 0 && corn == 0 && mid == 0)
        return maxl;

    moveMask = infoTables_.ckmv2bit[lm];

    for (m = 0; m < 10; m++) {

        if ((moveMask >> m & 1) != 0) {
            m += 0x42 >> m & 3;
            continue;
        }

        midx = coordinateTables_.MPermMove[mid][m];
        cornx = coordinateTables_.CPermMove[corn][coordinateTables_.SymMoveUD[csym][m]];
        csymx = coordinateTables_.SymMult[cornx & 0xf][csym];
        cornx >>= 4;
        edgex = coordinateTables_.EPermMove[edge][coordinateTables_.SymMoveUD[esym][m]];
        int8_t esymx = coordinateTables_.SymMult[edgex & 0xf][esym];
        edgex >>= 4;
        edgei = coords::getPermSymInv(coordinateTables_, edgex, esymx, false);
        corni = coords::getPermSymInv(coordinateTables_, cornx, csymx, true);

        prun = coords::getPruning(coordinateTables_.EPermCCombPPrun,
                                  (edgei >> 4) * info::N_COMB + coordinateTables_.CCombPConj[coordinateTables_.Perm2CombP[corni >> 4] & 0xff][coordinateTables_.SymMultInv[edgei & 0xf][corni & 0xf]]);
        if (prun > maxl + 1)
            return maxl - prun + 1;
        else if (prun >= maxl) {
            m += 0x42 >> m & 3 & (maxl - prun);
            continue;
        }

        prun = std::max(
                coords::getPruning(coordinateTables_.MCPermPrun,
                                   cornx * info::N_MPERM + coordinateTables_.MPermConj[midx][csymx]),
                coords::getPruning(coordinateTables_.EPermCCombPPrun,
                                   edgex * info::N_COMB + coordinateTables_.CCombPConj[coordinateTables_.Perm2CombP[cornx] & 0xff][coordinateTables_.SymMultInv[esymx][csymx]]));

        if(prun >= maxl) {
            m += 0x42 >> m & 3 & (maxl - prun);
            continue;
        }

        ret = phase2(edgex, esymx, cornx, csymx, midx, maxl - 1, depth + 1, m);

        if (ret >= 0) {
            move[depth] = info::ud2std[m];
            return ret;
        }

        if (ret < -2)
            break;

        if (ret < -1)
            m += 0x42 >> m & 3;
    }

    return -1;
}

std::string min2phase::Search::searchOpt() {
    int8_t maxprun1 = 0,  maxprun2 = 0;
    coords::CoordCube ud{};
    coords::CoordCube rl{};
    coords::CoordCube fb{};

    MIN2PHASE_OUTPUT("Optimal searching.")

    for (uint8_t i = 0; i < info::N_BASIC_MOVES; i++) {
        urfCoordCube[i].calcPrun(coordinateTables_);

        if (i < info::N_BASIC_MOVES/2)
            maxprun1 = std::max(maxprun1, urfCoordCube[i].prun);
        else
            maxprun2 = std::max(maxprun2, urfCoordCube[i].prun);
    }

    urfIdx = maxprun2 > maxprun1 ? 3 : 0;
    phase1Cubie[0] = urfCubieCube[urfIdx];

    for (length1 = 0; length1 < solLen; length1++) {
        ud = urfCoordCube[0 + urfIdx];
        rl = urfCoordCube[1 + urfIdx];
        fb = urfCoordCube[2 + urfIdx];

        if (ud.prun <= length1 && rl.prun <= length1 && fb.prun <= length1
            && phase1opt(ud, rl, fb, selfSym, length1, -1) == 0) {

            return !solution.isFound ? std::to_string(info::PROBE_LIMIT) : solution.toString();
        }
    }

    return !solution.isFound ? std::to_string(info::SHORT_DEPTH) : solution.toString();
}

int8_t min2phase::Search::phase1opt(coords::CoordCube ud, coords::CoordCube rl, coords::CoordCube fb, int64_t ssym, int8_t maxl, int8_t lm) {
    uint8_t axis, power, prun_ud, prun_rl, prun_fb, m;

#if MIN2PHASE_DEBUG > 1
    MIN2PHASE_OUTPUT("Phase 1 optimal.")
#endif

    if (ud.prun == 0 && rl.prun == 0 && fb.prun == 0 && maxl < 5) {
        maxDep2 = maxl;
        depth1 = length1 - maxl;
        return initPhase2Pre() == 0 ? 0 : 1;
    }

    for (axis = 0; axis < info::N_MOVES; axis += info::N_GROUP_MOVES) {
        if (axis == lm || axis == lm - 9)
            continue;

        for (power = 0; power < 3; power++) {
            m = axis + power;

            // Повороты оси U/D.
            prun_ud = std::max(nodeUD[maxl].doMovePrun(ud, m, coordinateTables_),nodeUD[maxl].doMovePrunConj(ud, m, coordinateTables_));

            if (prun_ud > maxl)
                break;
            else if (prun_ud == maxl)
                continue;

            // Повороты оси R/L.
            m = info::urfMove[2][m];

            prun_rl = std::max(nodeRL[maxl].doMovePrun(rl, m, coordinateTables_), nodeRL[maxl].doMovePrunConj(rl, m, coordinateTables_));
            if (prun_rl > maxl)
                break;
            else if (prun_rl == maxl)
                continue;

            // Повороты оси F/B.
            m = info::urfMove[2][m];

            prun_fb = std::max(nodeFB[maxl].doMovePrun(fb, m, coordinateTables_), nodeFB[maxl].doMovePrunConj(fb, m, coordinateTables_));

            if (prun_ud == prun_rl && prun_rl == prun_fb && prun_fb != 0)
                prun_fb++;

            if (prun_fb > maxl)
                break;
            else if (prun_fb == maxl)
                continue;

            m = info::urfMove[2][m];

            move[length1 - maxl] = m;
            valid1 = std::min((int8_t) valid1, (int8_t)(length1 - maxl));

            if (phase1opt(nodeUD[maxl], nodeRL[maxl], nodeFB[maxl], ssym & coordinateTables_.moveCubeSym[m], maxl - 1, axis) == 0)
                return 0;
        }
    }

    return 1;
}