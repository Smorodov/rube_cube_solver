/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * Файл объявляет агрегатный тип, объединяющий данные таблиц решателя.
 */
#ifndef MIN2PHASE_SOLVER_TABLES_H
#define MIN2PHASE_SOLVER_TABLES_H

#include "info.h"
#include "coords.h"

namespace min2phase { namespace detail {

/**
 * All precomputed data required by one solver instance.
 *
 * Агрегат можно инициализировать независимо от глобального хранилища.
 */
struct SolverTables {
    info::InfoTables info;
    coords::CoordinateTables coordinates;
};

/** Строит полный набор таблиц с независимым владением данными. */
inline void init(SolverTables& tables) {
    info::init(tables.info);
    coords::init(tables.coordinates, tables.info);
}

} }

#endif // MIN2PHASE_SOLVER_TABLES_H
