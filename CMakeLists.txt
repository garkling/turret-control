cmake_minimum_required(VERSION 3.25)
project(turret_control VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TURRET_BUILD_APP "build the Qt application" ON)
option(TURRET_BUILD_TESTS "build unit tests" ON)
option(TURRET_WARNINGS_AS_ERRORS "treat warnings as errors" OFF)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(Warnings)
include(Dependencies)

add_subdirectory(libs/contract)
add_subdirectory(libs/input)
add_subdirectory(libs/core)
add_subdirectory(libs/transport)
add_subdirectory(libs/world)
add_subdirectory(libs/session)

if(WIN32)
    add_subdirectory(libs/platform)
    add_subdirectory(tools/input_probe)
endif()

if(TURRET_BUILD_APP)
    add_subdirectory(app)
endif()

if(TURRET_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
