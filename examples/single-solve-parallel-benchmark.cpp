/**
 * Сравнивает последовательное и внутреннее OpenMP-решение одного и того же куба.
 * Построение таблиц и подготовка facelets исключены из измеряемого интервала.
 */
#include <min2phase/min2phase.h>
#include <omp.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
const char* const SCRAMBLE = "R U2 F' L2 D B2 R' U F2 D' L B' U2 R2 F D2 L' U' B R2 D F' L2 U B2";

bool isCorrect(min2phase::Solver& solver, const std::string& cube,
               const std::string& inverseSolution) {
    return !inverseSolution.empty() && solver.fromScramble(inverseSolution) == cube;
}
}

int main(int argc, char** argv) {
    const int repetitions = argc > 1 ? std::atoi(argv[1]) : 3;
    const int threads = argc > 2 ? std::atoi(argv[2]) : 0;
    if (repetitions < 1 || threads < 0) {
        std::cerr << "Использование: single-solve-parallel-benchmark [повторы>=1] [потоки>=0]\n";
        return 2;
    }

    omp_set_dynamic(0);
    min2phase::Solver solver;
    solver.init();
    const std::string cube = solver.fromScramble(SCRAMBLE);

    // Прогрев обоих путей выполняется до измерения.
    const std::string warmSequential = solver.solve(cube, 31, 100000, 100000,
        min2phase::INVERSE_SOLUTION, nullptr);
    const std::string warmParallel = solver.solveParallel(cube, 31, 100000, 100000,
        min2phase::INVERSE_SOLUTION, threads, nullptr);
    if (!isCorrect(solver, cube, warmSequential) || !isCorrect(solver, cube, warmParallel)) {
        std::cerr << "Ошибка корректности на прогреве\n";
        return 1;
    }

    double sequentialSeconds = 0.0;
    double parallelSeconds = 0.0;
    bool sequentialCorrect = true;
    bool parallelCorrect = true;

    const double sequentialStart = omp_get_wtime();
    for (int i = 0; i < repetitions; ++i) {
        const std::string result = solver.solve(cube, 31, 100000, 100000,
            min2phase::INVERSE_SOLUTION, nullptr);
        const bool correct = isCorrect(solver, cube, result);
        if (!correct) std::cerr << "Некорректное последовательное решение: [" << result << "]\n";
        sequentialCorrect = sequentialCorrect && correct;
    }
    sequentialSeconds = omp_get_wtime() - sequentialStart;

    const double parallelStart = omp_get_wtime();
    for (int i = 0; i < repetitions; ++i) {
        const std::string result = solver.solveParallel(cube, 31, 100000, 100000,
            min2phase::INVERSE_SOLUTION, threads, nullptr);
        const bool correct = isCorrect(solver, cube, result);
        if (!correct) std::cerr << "Некорректное параллельное решение: [" << result << "]\n";
        parallelCorrect = parallelCorrect && correct;
    }
    parallelSeconds = omp_get_wtime() - parallelStart;

    std::cout << "Один и тот же куб: " << SCRAMBLE << '\n'
              << "Повторов: " << repetitions << '\n'
              << "Запрошено потоков: " << (threads > 0 ? threads : omp_get_max_threads()) << '\n'
              << "Максимум URF-задач: 6\n"
              << "Последовательно: " << sequentialSeconds << " с\n"
              << "Внутренний OpenMP: " << parallelSeconds << " с\n";
    if (parallelSeconds > 0.0)
        std::cout << "Ускорение: " << sequentialSeconds / parallelSeconds << "x\n";
    std::cout << "Решения корректны: "
              << ((sequentialCorrect && parallelCorrect) ? "да" : "нет") << '\n';

    return sequentialCorrect && parallelCorrect ? 0 : 1;
}
