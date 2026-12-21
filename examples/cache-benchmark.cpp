#include <min2phase/min2phase.h>

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
typedef std::chrono::steady_clock Clock;

template<typename Function>
double measureMilliseconds(Function function) {
    const Clock::time_point start = Clock::now();
    if (!function()) return -1.0;
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

bool fileSize(const std::string& path, unsigned long long& size) {
    std::ifstream input(path.c_str(), std::ios::binary | std::ios::ate);
    if (!input) return false;
    const std::streamoff end = input.tellg();
    if (end < 0) return false;
    size = static_cast<unsigned long long>(end);
    return true;
}
}

int main() {
    const std::string path = "min2phase-cache-benchmark.m2pc";
    min2phase::Solver source;
    source.init();

    const int iterations = 5;
    double writeTotal = 0.0;
    for (int i = 0; i < iterations; ++i) {
        const double elapsed = measureMilliseconds([&]() { return source.writeFile(path); });
        if (elapsed < 0.0) {
            std::cerr << "Cache write failed\n";
            std::remove(path.c_str());
            return 1;
        }
        writeTotal += elapsed;
    }

    unsigned long long bytes = 0;
    if (!fileSize(path, bytes)) {
        std::cerr << "Cannot determine cache size\n";
        std::remove(path.c_str());
        return 1;
    }

    double loadTotal = 0.0;
    for (int i = 0; i < iterations; ++i) {
        min2phase::Solver destination;
        const double elapsed = measureMilliseconds([&]() { return destination.loadFile(path); });
        if (elapsed < 0.0) {
            std::cerr << "Cache load failed\n";
            std::remove(path.c_str());
            return 1;
        }
        loadTotal += elapsed;
    }

    std::remove(path.c_str());
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Cache size: " << bytes << " bytes\n";
    std::cout << "Iterations: " << iterations << '\n';
    std::cout << "Average write: " << (writeTotal / iterations) << " ms\n";
    std::cout << "Average load: " << (loadTotal / iterations) << " ms\n";
    std::cout << "Streaming buffer per I/O operation: 65536 bytes\n";
    return 0;
}
