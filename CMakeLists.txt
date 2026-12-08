cmake_minimum_required(VERSION 3.25)

project(
    WoWAssetLibrary
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++ configuration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Project options
option(WOW_BUILD_TOOLS "Build asset inspection tools" ON)
option(WOW_BUILD_TESTS "Build unit tests" ON)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(CompilerWarnings)

include(FetchContent)

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(nlohmann_json)

# Core library
add_subdirectory(src)

# Diagnostic tools
if(WOW_BUILD_TOOLS)
    add_subdirectory(tools/asset_inspector)
endif()

# Unit tests
if(WOW_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()