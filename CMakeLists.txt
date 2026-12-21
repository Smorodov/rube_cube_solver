cmake_minimum_required(VERSION 3.13)
project(min2phase)

set(CMAKE_CXX_STANDARD 14)

include_directories(include)

add_library(min2phase STATIC
        src/info.h
        src/SolverTables.h
        src/CubieCube.h
        src/coords.h
        src/Search.h
        src/tests.h
        src/http.h
        src/info.cpp
        src/CubieCube.cpp
        src/coords.cpp
        src/Search.cpp
        src/tools.cpp
        src/min2phase.cpp
        src/Solver.cpp
        src/TableCache.h
        src/TableCache.cpp
        src/http.cpp
        src/tests.cpp)

target_link_libraries(min2phase PRIVATE pthread)

# OpenMP включается в основную библиотеку только при наличии toolchain-поддержки.
# Публичный API не включает omp.h; без OpenMP solveParallel() безопасно переходит
# на обычный последовательный solve().
find_package(OpenMP QUIET)
if(OpenMP_CXX_FOUND)
    target_link_libraries(min2phase PUBLIC OpenMP::OpenMP_CXX)
    message(STATUS "OpenMP найден: доступен внутренний параллельный поиск одного куба")
else()
    message(STATUS "OpenMP не найден: solveParallel() использует последовательный поиск")
endif()

add_executable(example
        examples/example.cpp)

add_executable(benchmark
        examples/benchmark.cpp)

add_executable(cache-benchmark
        examples/cache-benchmark.cpp)

add_executable(profile
        examples/profile.cpp)

add_executable(tests
        examples/tests.cpp)

add_executable(server-example
        examples/server-example.cpp)

target_link_libraries(example min2phase)
target_link_libraries(benchmark min2phase)
target_link_libraries(cache-benchmark min2phase)
target_include_directories(profile PRIVATE src)
target_link_libraries(profile min2phase)
target_link_libraries(tests min2phase)
target_link_libraries(server-example min2phase)

# Внутренний параллельный поиск одного куба и исторический benchmark
# пропускной способности независимых запросов.
if(OpenMP_CXX_FOUND)
    add_executable(single-solve-parallel-benchmark
            examples/single-solve-parallel-benchmark.cpp)
    target_link_libraries(single-solve-parallel-benchmark min2phase)

    add_executable(parallel-benchmark examples/parallel-benchmark.cpp)
    target_link_libraries(parallel-benchmark min2phase)
endif()
