/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 *
 * В файле объявлены вспомогательные инструменты: генератор случайных состояний,
 * преобразование последовательности ходов в состояние кубика, бенчмарки, тесты,
 * проверка корректности состояния и генератор «суперфлипа». 
 */


#ifndef MIN2PHASE_TOOLS_H
#define MIN2PHASE_TOOLS_H 1

#include <cstdint>
#include <string>
#include <min2phase/min2phase.h>

/**
 * Вспомогательные функции для работы с кубиком.
 */
namespace min2phase { namespace tools {

    /**
     * Задаёт начальное значение генератора случайных чисел.
     *
     * @param seed : начальное значение генератора.
     */
    void setRandomSeed(uint32_t seed);

    /**
     * Создаёт случайное состояние кубика.
     *
     * @return : строка случайного состояния кубика.
     */
    std::string randomCube();

    /**
     * Строит состояние кубика по последовательности ходов скрембла.
     *
     * @param s : последовательность ходов.
     * @return  : полученное состояние кубика.
     */
    std::string fromScramble(const Solver& solver, const std::string &s);

    /**
     * Создаёт состояние «суперфлип», в котором каждое ребро
     * перевёрнуто.
     *
     * @return  : строка состояния «суперфлип», в котором перевёрнуты все рёбра.
     */
    std::string superFlip();

    /**
     * Выводит результаты измерения производительности.
     */
    void benchmark();

    /**
     * Проверяет корректность входного состояния кубика.
     *
     * @return  : код обнаруженной ошибки.
     */
    int8_t verify(const Solver& solver, const std::string& facelets);

    /**
     * Запускает тесты алгоритма.
     */
    void testAlgorithm();

}   }

#endif //MIN2PHASE_TOOLS_H