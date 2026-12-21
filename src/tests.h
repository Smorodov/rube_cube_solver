/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * This program comes with ABSOLUTELY NO WARRANTY; for details type `show w'.
 * This is free software, and you are welcome to redistribute it
 * under certain conditions; type `show c' for details.
 *
 * Файл содержит тесты алгоритма: проверку кодов ошибок,
 * корректности поиска и получаемых решений.
 */

#ifndef MIN2PHASE_TESTS_H
#define MIN2PHASE_TESTS_H

namespace min2phase{ namespace tests{

    /**
     * Verifies independent initialization of InfoTables.
     */

    /**
     * Проверяет независимое построение полных экземпляров SolverTables.
     */
    void testSolverTablesIsolation();
    void testSolverInstances();
    void testSolverCache();
    void testSolverLifecycleConcurrency();
    void testPhase1FrontierSnapshot();

    /**
     * Проверяет завершение и детерминированность повторной инициализации таблиц.
     */

    /**
     * Проверяет вспомогательные функции инструментов на независимо принадлежащем наборе таблиц.
     */
    void testToolsExplicitContext();

    /**
     * Проверяет обработку некорректной входной строки.
     */
    void testInput(const Solver& solver);

    /**
     * Проверяет обработку ошибочных параметров поиска.
     */
    void testSearchError(const Solver& solver);

    /**
     * Проверяет, что алгоритм формирует корректное решение.
     */
    void testSearch(const Solver& solver);

}   }

#endif //MIN2PHASE_TESTS_H
