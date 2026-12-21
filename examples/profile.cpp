/**
 * Диагностическое измерение времени построения таблиц, использования памяти
 * и поиска на детерминированном наборе состояний. Эта программа не заменяет
 * специализированный микробенчмарк; сравнивайте повторные запуски одной сборки
 * на одной и той же машине.
 */
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

#include "SolverTables.h"
#include "Search.h"

namespace {
    typedef std::chrono::steady_clock Clock;
    double milliseconds(const Clock::time_point& start) {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }
}

int main() {
    using namespace min2phase;
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "min2phaseCXX diagnostic profile\n";
    std::cout << "C++ standard: " << __cplusplus << "\n";
    std::cout << "sizeof(InfoTables): " << sizeof(info::InfoTables) << " bytes\n";
    std::cout << "sizeof(CoordinateTables): " << sizeof(coords::CoordinateTables) << " bytes\n";
    std::cout << "sizeof(SolverTables): " << sizeof(detail::SolverTables) << " bytes\n";

    std::unique_ptr<detail::SolverTables> tables(new detail::SolverTables());
    const Clock::time_point totalStart = Clock::now();
    const Clock::time_point infoStart = Clock::now();
    info::init(tables->info);
    const double infoMs = milliseconds(infoStart);

    coords::CoordinateBuildProfile coordinateProfile;
    const Clock::time_point coordinateStart = Clock::now();
    coords::init(tables->coordinates, tables->info, &coordinateProfile);
    const double coordinateMs = milliseconds(coordinateStart);
    const double totalBuildMs = milliseconds(totalStart);

    std::cout << "\nTable construction (ms):\n";
    std::cout << "  combinatorial info: " << infoMs << "\n";
    std::cout << "  coordinate base/symmetry: " << coordinateProfile.baseTablesMs << "\n";
    std::cout << "  permutation move tables: " << coordinateProfile.permutationMoveTablesMs << "\n";
    std::cout << "  orientation move tables: " << coordinateProfile.orientationMoveTablesMs << "\n";
    std::cout << "  pruning tables: " << coordinateProfile.pruningTablesMs << "\n";
    const char* pruningNames[] = {"MCPerm", "PermCombP", "SliceTwist", "SliceFlip", "TwistFlip"};
    std::cout << "\nPruning-table inner-loop profile:\n";
    for (size_t i = 0; i < 5; ++i) {
        const coords::PruningTableBuildProfile& p = coordinateProfile.pruning[i];
        std::cout << "  " << pruningNames[i] << ": " << p.elapsedMs << " ms"
                  << ", depth_passes=" << p.depthPasses
                  << ", scanned_entries=" << p.scannedEntries
                  << ", selected_entries=" << p.selectedEntries
                  << ", move_attempts=" << p.moveAttempts
                  << ", symmetry_checks=" << p.symmetryChecks
                  << ", discovered_entries=" << p.discoveredEntries << "\n";
    }
    std::cout << "  coordinate total: " << coordinateMs << "\n";
    std::cout << "  complete table build: " << totalBuildMs << "\n";

    const std::string cube = "YYWOYYGBOGGOOBRWBGRRYOOWWRROWBOWWBYRRGYWGYYBBGRBGRGWBO";
    const int probeMins[] = {0, 640, 2560, 10240};
    const int iterations = 5;
    std::cout << "\nDeterministic search profile (" << iterations << " iterations):\n";
    for (size_t i = 0; i < sizeof(probeMins) / sizeof(probeMins[0]); ++i) {
        double totalMs = 0.0;
        std::string lastResult;
        for (int n = 0; n < iterations; ++n) {
            Search search(tables->info, tables->coordinates);
            const Clock::time_point start = Clock::now();
            lastResult = search.solve(cube, 31, 100000, probeMins[i], 0, nullptr);
            totalMs += milliseconds(start);
        }
        std::cout << "  probeMin=" << probeMins[i]
                  << " average=" << (totalMs / iterations)
                  << " ms result_length=" << lastResult.size() << "\n";
    }
    std::cout << "\nNote: sizeof reports in-object table storage; it excludes allocator/runtime overhead.\n";
    return 0;
}
