cmake_minimum_required(VERSION 3.21)
project(dronity_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

add_library(engine STATIC src/curve.cpp)
target_include_directories(engine PUBLIC include)

add_executable(engine_tests tests/curve_tests.cpp)
target_link_libraries(engine_tests PRIVATE engine)
add_test(NAME curve_tests COMMAND engine_tests)
