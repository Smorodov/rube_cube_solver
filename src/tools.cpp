/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 */

#include <min2phase/tools.h>
#include <memory>
#include <chrono>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <min2phase/min2phase.h>
#include "tests.h"
#include "Search.h"
#include "tools_internal.h"

namespace min2phase { namespace tools {

    /**
     * Путь к временному файлу с названием модели процессора.
     */
    #ifdef __linux__
    #define FILE_PATH "/tmp/cpu_model_cube.txt"
    #elif defined(_WIN32)
    #define FILE_PATH "cpu_model_cube.txt"
    #endif

    /**
     * Количество повторных запусков инициализации координат.
     */
    static const int8_t N_INIT_BENCH = 10;

    /**
     * Количество случайных состояний для измерения скорости поиска.
     */
    static const int8_t N_SOL_BENCH = 20;

    /**
     * Минимальный лимит проверок при измерении коротких решений.
     */
    static const int16_t MIN_PROBES_LIMIT = 10240;

    // Задаёт начальное значение генератора случайных чисел.
    void setRandomSeed(uint32_t seed) {
        std::srand(seed);
    }

    // Создаёт случайный кубик с использованием явно переданного набора таблиц.
    std::string internal::randomCube() {
        CubieCube cube;
        int8_t parity;
        int16_t cornerOri, edgeOri;
        uint16_t cornerPerm;
        int32_t edgePerm;

        cornerPerm = std::rand() % (info::N_PERM + 1);
        cornerOri = std::rand() % (info::N_TWIST + 1);
        edgeOri = std::rand() % (info::N_FLIP + 1);
        parity = CubieCube::getNParity(cornerPerm, info::NUMBER_CORNER);
        do {
            edgePerm = std::rand() % (info::FULL_E_PERM + 1);
        } while (CubieCube::getNParity(edgePerm, info::NUMBER_EDGES) != parity);
        cube.setCoords(cornerPerm, cornerOri, edgePerm, edgeOri);
        return CubieCube::toFaceCube(cube);
    }

    std::string internal::fromScramble(const int8_t scramble[], uint8_t length,
                                             const coords::CoordinateTables& coordinateTables) {
        CubieCube c1, c2, tmp;
        for (uint8_t i = 0; i < length; ++i) {
            if (scramble[i] < 0 || scramble[i] >= info::N_MOVES) return "";
            CubieCube::cornMult(c1, coordinateTables.moveCube[scramble[i]], c2);
            CubieCube::edgeMult(c1, coordinateTables.moveCube[scramble[i]], c2);
            tmp = c1; c1 = c2; c2 = tmp;
        }
        return CubieCube::toFaceCube(c1);
    }

    std::string randomCube() {
        return internal::randomCube();
    }

    // Преобразует последовательность ходов в состояние через явно выбранный Solver.
    std::string fromScramble(const Solver& solver, const std::string& scramble) {
        return solver.fromScramble(scramble);
    }

    // Генерирует состояние «суперфлип».
    std::string superFlip(){
        return CubieCube::toFaceCube(CubieCube(0, 0, 0, info::N_FLIP-1));
    }

    /**
     * Измеряет время инициализации координат.
     *
     * @return      : среднее время инициализации.
     */
    static double benchInit() {
        using namespace std::chrono;

        double time_elapsed = 0.0;
        time_point<high_resolution_clock> begin, end;
        int i;

        for (i = 0; i < N_INIT_BENCH; i++) {
            Solver solver;
            begin = high_resolution_clock::now();
            solver.init();
            end = high_resolution_clock::now();

            time_elapsed += duration<double, std::milli>(end - begin).count();
        }

        return time_elapsed / N_INIT_BENCH;
    }

    /**
     * Измеряет производительность поиска решения.
     *
     * @param avgMove       : адрес для записи среднего числа ходов.
     * @param probeMin      : минимальное число проверяемых кандидатов.
     * @param avgTime       : адрес для записи среднего времени поиска.
     * @param maxMoves      : максимальная длина решения.
     */
    static void benchSearch(Solver& solver, double *avgMove, int32_t probeMin, double *avgTime, int8_t maxMoves) {
        using namespace std::chrono;

        std::string randState;
        time_point<high_resolution_clock> begin, end;
        uint8_t usedMoves;
        long movesCount = 0;
        int i;

        *avgTime = 0;

        for (i = 0; i < N_SOL_BENCH; i++) {
            randState = min2phase::tools::randomCube();
            begin = high_resolution_clock::now();
            solver.solve(randState, maxMoves, 1000000, probeMin, 0, &usedMoves);
            end = high_resolution_clock::now();

            *avgTime += duration<double, std::milli>(end - begin).count();
            movesCount += usedMoves;
        }

        *avgTime /= N_SOL_BENCH;

        *avgMove = (float) movesCount / N_SOL_BENCH;
    }

    /**
     * Возвращает сведения о модели процессора и операционной системе.
     *
     * @return          : название модели процессора.
     */
    static std::string getCPUname() {
        std::string cpuName;
        std::ifstream cpuNameFile;

    #ifdef __linux__

        system(R"(cat /proc/cpuinfo | grep "model name" | cut -f2 -d":" | cut -c2- > )" FILE_PATH);
        cpuNameFile.open(FILE_PATH);
        getline(cpuNameFile, cpuName);
        cpuNameFile.close();
        system("rm " FILE_PATH);
        cpuName += " (OS Linux)";

    #elif defined(_WIN32)

        system("wmic cpu get name > " FILE_PATH);
        cpuNameFile.open(FILE_PATH);
        getline(cpuNameFile, cpuName);
        getline(cpuNameFile, cpuName);
        cpuNameFile.close();
        system("del " FILE_PATH);
        cpuName += " (OS Windows)";

    #else
        cpuName = "undefined";
    #endif

        return cpuName;
    }

    /**
     * Выводит результаты измерения производительности.
     */
    void benchmark() {
        using namespace std;
        Solver solver;
        double avgTime, avgMoves;

        cout << "CPU model: " << getCPUname() << endl;

        const uint32_t benchmarkSeed = UINT32_C(20261129);
        min2phase::tools::setRandomSeed(benchmarkSeed);
        cout << "Benchmark seed: " << benchmarkSeed << endl;

        cout << fixed << setprecision(2) << "Init time average: " << benchInit() << "ms\n\n";

        cout << "| probeMin | Avg Length |   Time   |\n|:--------:|:----------:|:--------:|\n";
        for (int32_t probe = 5; probe <= MIN_PROBES_LIMIT; probe *= 2) {
            benchSearch(solver, &avgMoves, probe, &avgTime, 31);

            cout << "|" << fixed << setw(7) << probe << "   |";
            cout << fixed << setprecision(2) << setw(8) << avgMoves << "    |";
            cout << fixed << setprecision(2) << setw(7) << avgTime << " ms |\n";
        }

        cout << "\n|   Time    |  Max Moves |\n|:---------:|:----------:|\n";
        for (int8_t maxDepth = 31; maxDepth >= 20; maxDepth--) {
            benchSearch(solver, &avgMoves, 0, &avgTime, maxDepth);

            cout << "|" << fixed << setprecision(2) << setw(6) << avgTime << " ms   |";
            cout << fixed << setprecision(2) << setw(7) << (int32_t) maxDepth << "     |\n";
        }
    }

    int8_t internal::verify(const std::string& facelets,
                                 const info::InfoTables& infoTables,
                                 const coords::CoordinateTables& coordinateTables) {
        Search search(infoTables, coordinateTables);
        return search.verify(facelets);
    }

    int8_t verify(const Solver& solver, const std::string& facelets) {
        return solver.verify(facelets);
    }

    // Запуск тестов.
    void testAlgorithm(){
        Solver solver;
        solver.init();
        (void)verify(solver, "UUUUUUUUURRRRRRRRRFFFFFFFFFDDDDDDDDDLLLLLLLLLBBBBBBBBB");

        tests::testSolverTablesIsolation();
        tests::testSolverInstances();
        tests::testSolverCache();
        tests::testSolverLifecycleConcurrency();
        tests::testPhase1FrontierSnapshot();
        tests::testToolsExplicitContext();
        tests::testInput(solver);
        tests::testSearchError(solver);
        tests::testSearch(solver);
    }
} }
