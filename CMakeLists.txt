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