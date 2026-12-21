#ifndef MIN2PHASE_TABLE_CACHE_H
#define MIN2PHASE_TABLE_CACHE_H

#include <iosfwd>
#include <cstdint>
#include "coords.h"

namespace min2phase { namespace detail {

bool writeTableCache(std::ostream& output, const coords::CoordinateTables& tables);
// При ошибке таблицы могут быть заполнены частично; вызывающая сторона обязана передать неопубликованное временное хранилище.
bool readTableCache(std::istream& input, coords::CoordinateTables& tables);

} }
#endif
