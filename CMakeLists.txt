cmake_minimum_required(VERSION 3.15)
project(cppmem VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_library(cppmem STATIC
    src/mem_process.cpp
    src/mem_rw.cpp
    src/mem_regions.cpp
    src/mem_scan.cpp
    src/mem_ptr.cpp
    src/mem_patch.cpp
)
target_compile_definitions(cppmem PRIVATE _CRT_SECURE_NO_WARNINGS)
target_compile_options(cppmem PRIVATE /W4)

add_executable(cppmem_test test/test.cpp)
target_link_libraries(cppmem_test PRIVATE cppmem)

add_executable(plants_vs_zombies_example examples/plants_vs_zombies.cpp)
target_link_libraries(plants_vs_zombies_example PRIVATE cppmem)
