/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 *
 * Эксперимент по пропускной способности независимых запросов Solver::solve().
 * OpenMP применяется только в этом исполняемом файле; библиотека min2phase
 * и её публичный API не получают зависимости от OpenMP.
 */

#include <min2phase/min2phase.h>

#include <omp.h>

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

const char* const SCRAMBLES[] = {
    "R U R' U' F2 D L2 B U2 R2 F' D2 L U' B2",
    "F R2 U' L B2 D R' U2 F2 L' D2 B' U R2",
    "U2 F' L2 D B R2 U' F2 D' L B2 R' U2",
    "L U2 B' R2 D F2 U' L2 D' B R' F U2",
    "B2 D R U' F2 L' D2 B U R2 F' L2 U'",
    "D' R2 F U2 B' L2 U R' F2 D B2 L U'",
    "R' F2 D L2 U' B R2 D' F U2 L' B2",
    "F2 U L' D2 R B2 U' F R2 D' L2 B' U2"
};

std::vector<std::string> makeInputs(min2phase::Solver& solver, int count) {
    const int scrambleCount = static_cast<int>(sizeof(SCRAMBLES) / sizeof(SCRAMBLES[0]));
    std::vector<std::string> inputs;
    inputs.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        inputs.push_back(solver.fromScramble(SCRAMBLES[i % scrambleCount]));
    }
    return inputs;
}

bool runOne(min2phase::Solver& solver, const std::string& facelets,
            std::string& result) {
    result = solver.solve(facelets, 31, 100000, 0, 0, nullptr);
    return !result.empty();
}

} // namespace

int main(int argc, char* argv[]) {
    int taskCount = 64;
    int requestedThreads = 0;
    if (argc > 1) taskCount = std::atoi(argv[1]);
    if (argc > 2) requestedThreads = std::atoi(argv[2]);
    if (taskCount < 1 || requestedThreads < 0) {
        std::cerr << "Использование: parallel-benchmark [число_задач>=1] [потоки>=0]\n";
        return 2;
    }

    if (requestedThreads > 0) omp_set_num_threads(requestedThreads);
    omp_set_dynamic(0);

    min2phase::Solver solver;
    std::cout << "Инициализация таблиц..." << std::flush;
    solver.init();
    std::cout << " готово\n";

    const std::vector<std::string> inputs = makeInputs(solver, taskCount);
    std::vector<std::string> sequentialResults(static_cast<std::size_t>(taskCount));
    std::vector<std::string> parallelResults(static_cast<std::size_t>(taskCount));
    std::vector<unsigned char> sequentialOk(static_cast<std::size_t>(taskCount), 0);
    std::vector<unsigned char> parallelOk(static_cast<std::size_t>(taskCount), 0);

    const double sequentialStart = omp_get_wtime();
    for (int i = 0; i < taskCount; ++i) {
        sequentialOk[static_cast<std::size_t>(i)] =
            runOne(solver, inputs[static_cast<std::size_t>(i)],
                   sequentialResults[static_cast<std::size_t>(i)]) ? 1 : 0;
    }
    const double sequentialSeconds = omp_get_wtime() - sequentialStart;

    const double parallelStart = omp_get_wtime();
#pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < taskCount; ++i) {
        parallelOk[static_cast<std::size_t>(i)] =
            runOne(solver, inputs[static_cast<std::size_t>(i)],
                   parallelResults[static_cast<std::size_t>(i)]) ? 1 : 0;
    }
    const double parallelSeconds = omp_get_wtime() - parallelStart;

    int sequentialSuccess = 0;
    int parallelSuccess = 0;
    bool equivalent = true;
    for (int i = 0; i < taskCount; ++i) {
        sequentialSuccess += sequentialOk[static_cast<std::size_t>(i)] != 0;
        parallelSuccess += parallelOk[static_cast<std::size_t>(i)] != 0;
        if (sequentialOk[static_cast<std::size_t>(i)] != parallelOk[static_cast<std::size_t>(i)] ||
            sequentialResults[static_cast<std::size_t>(i)] != parallelResults[static_cast<std::size_t>(i)]) {
            equivalent = false;
        }
    }

    std::cout << "Задач: " << taskCount << '\n'
              << "Потоков OpenMP: " << omp_get_max_threads() << '\n'
              << "Последовательно: " << sequentialSeconds << " с, успешно: "
              << sequentialSuccess << '/' << taskCount << '\n'
              << "Параллельно:     " << parallelSeconds << " с, успешно: "
              << parallelSuccess << '/' << taskCount << '\n';
    if (parallelSeconds > 0.0) {
        std::cout << "Ускорение:       " << sequentialSeconds / parallelSeconds << "x\n";
    }
    std::cout << "Результаты идентичны: " << (equivalent ? "да" : "нет") << '\n';

    return (sequentialSuccess == taskCount && parallelSuccess == taskCount && equivalent) ? 0 : 1;
}
