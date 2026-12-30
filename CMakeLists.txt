cmake_minimum_required(VERSION 3.16)
project(curva_abc_cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(abc_core
    src/abc_engine.cpp
    src/report_writer.cpp
)
target_include_directories(abc_core PUBLIC include)
target_compile_options(abc_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(curva_abc src/main.cpp)
target_link_libraries(curva_abc PRIVATE abc_core)
target_compile_options(curva_abc PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_executable(abc_tests tests/abc_tests.cpp)
target_link_libraries(abc_tests PRIVATE abc_core)
target_compile_options(abc_tests PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME abc_core_tests COMMAND abc_tests)
