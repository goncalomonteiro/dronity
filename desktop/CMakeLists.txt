cmake_minimum_required(VERSION 3.21)
project(dronity_desktop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)

add_library(project_package
    src/project_package.cpp
)

target_include_directories(project_package PUBLIC include)

target_link_libraries(project_package PRIVATE SQLite::SQLite3)

add_executable(desktop src/main.cpp)
target_link_libraries(desktop PRIVATE project_package)

# Tests
enable_testing()
add_executable(desktop_tests tests/package_tests.cpp)
target_link_libraries(desktop_tests PRIVATE project_package)
add_test(NAME desktop_package_tests COMMAND desktop_tests)
