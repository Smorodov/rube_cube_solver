/** Внутренние вспомогательные функции инструментов, явно принимающие таблицы. */
#ifndef MIN2PHASE_TOOLS_INTERNAL_H
#define MIN2PHASE_TOOLS_INTERNAL_H

#include <cstdint>
#include <string>
#include "info.h"
#include "coords.h"

namespace min2phase { namespace tools { namespace internal {

std::string randomCube();
std::string fromScramble(const int8_t scramble[], uint8_t length,
                         const coords::CoordinateTables& coordinateTables);
int8_t verify(const std::string& facelets,
              const info::InfoTables& infoTables,
              const coords::CoordinateTables& coordinateTables);

} } }
#endif
