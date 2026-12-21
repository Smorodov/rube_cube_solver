/**
 * min2phaseCXX Copyright (C) 2022 Borgo Federico
 * Independent, snapshot-based solver implementation.
 */
#include <min2phase/min2phase.h>

#include <fstream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <utility>

#include "Search.h"
#include "CubieCube.h"
#include "SolverTables.h"
#include "TableCache.h"

namespace min2phase {

struct Solver::Impl {
    mutable std::mutex buildMutex;
    mutable std::shared_ptr<const detail::SolverTables> tables;

    std::shared_ptr<const detail::SolverTables> snapshot() const {
        std::shared_ptr<const detail::SolverTables> current = std::atomic_load(&tables);
        if (current) return current;

        std::lock_guard<std::mutex> lock(buildMutex);
        current = std::atomic_load(&tables);
        if (current) return current;

        std::shared_ptr<detail::SolverTables> built =
            std::make_shared<detail::SolverTables>();
        detail::init(*built);
        current = built;
        std::atomic_store(&tables, current);
        return current;
    }
};

Solver::Solver() : impl_(new Impl()) {}
Solver::~Solver() = default;
Solver::Solver(Solver&&) noexcept = default;
Solver& Solver::operator=(Solver&&) noexcept = default;

void Solver::init() const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");
    (void)impl_->snapshot();
}

bool Solver::writeFile(const std::string& name) const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");
    const std::shared_ptr<const detail::SolverTables> tables = impl_->snapshot();
    std::ofstream out(name.c_str(), std::ios::binary | std::ios::out);
    if (!out) return false;
    return detail::writeTableCache(out, tables->coordinates);
}

bool Solver::loadFile(const std::string& name) const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");

    std::ifstream in(name.c_str(), std::ios::binary | std::ios::in);
    if (!in) return false;

    // Декодирует данные во временное закрытое хранилище. Данные, видимые поиску, не меняются,
    // пока не проверены заголовок, содержимое, контрольная сумма и конец файла.
    std::shared_ptr<detail::SolverTables> loaded =
        std::make_shared<detail::SolverTables>();
    info::init(loaded->info);
    if (!detail::readTableCache(in, loaded->coordinates)) return false;

    std::shared_ptr<const detail::SolverTables> published = loaded;
    std::lock_guard<std::mutex> lock(impl_->buildMutex);
    std::atomic_store(&impl_->tables, published);
    return true;
}

int8_t Solver::verify(const std::string& facelets) const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");
    const std::shared_ptr<const detail::SolverTables> tables = impl_->snapshot();
    Search search(tables->info, tables->coordinates);
    return search.verify(facelets);
}

std::string Solver::fromScramble(const std::string& scramble) const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");
    const std::shared_ptr<const detail::SolverTables> tables = impl_->snapshot();
    std::unique_ptr<int8_t[]> moves(new int8_t[scramble.size() + 1]);
    int count = 0;
    int axis = -1;
    for (size_t i = 0; i < scramble.size(); ++i) {
        switch (scramble[i]) {
            case 'U': axis = 0; break; case 'R': axis = 3; break;
            case 'F': axis = 6; break; case 'D': axis = 9; break;
            case 'L': axis = 12; break; case 'B': axis = 15; break;
            case ' ': if (axis != -1) moves[count++] = static_cast<int8_t>(axis); axis = -1; break;
            case '2': if (axis != -1) ++axis; break;
            case '\'': if (axis != -1) axis += 2; break;
            default: break;
        }
    }
    if (axis != -1) moves[count++] = static_cast<int8_t>(axis);
    CubieCube c1, c2, tmp;
    for (int i = 0; i < count; ++i) {
        if (moves[i] < 0 || moves[i] >= info::N_MOVES) return std::string();
        CubieCube::cornMult(c1, tables->coordinates.moveCube[moves[i]], c2);
        CubieCube::edgeMult(c1, tables->coordinates.moveCube[moves[i]], c2);
        tmp = c1; c1 = c2; c2 = tmp;
    }
    return CubieCube::toFaceCube(c1);
}

std::string Solver::solve(const std::string& facelets, int8_t maxDepth,
                          int32_t probeMax, int32_t probeMin, int8_t verbose,
                          uint8_t* usedMoves) const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");
    const std::shared_ptr<const detail::SolverTables> tables = impl_->snapshot();
    Search search(tables->info, tables->coordinates);
    return search.solve(facelets, maxDepth, probeMax, probeMin, verbose, usedMoves);
}

std::string Solver::solveParallel(const std::string& facelets, int8_t maxDepth,
                                  int32_t probeMax, int32_t probeMin, int8_t verbose,
                                  int32_t threads, uint8_t* usedMoves) const {
    if (!impl_) throw std::logic_error("Solver is in a moved-from state");
    const std::shared_ptr<const detail::SolverTables> tables = impl_->snapshot();
    Search search(tables->info, tables->coordinates);
    return search.solveParallel(facelets, maxDepth, probeMax, probeMin, verbose, threads, usedMoves);
}

} // namespace min2phase
