# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.28)
project(GuitarComposer VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(GUITARCOMPOSER_BUILD_PLUGIN "Build the JUCE plugin and standalone app" ON)
option(GUITARCOMPOSER_BUILD_TESTS "Build the test suites" ON)
option(GUITARCOMPOSER_BUILD_LAB "Build the developer lab into the plugin" OFF)
option(GUITARCOMPOSER_COPY_PLUGINS "Copy the plugins into ~/.vst3, ~/.lv2 and ~/.clap after building" ON)

if(MSVC)
    # Users don't need to install the Visual C++ Redistributable.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>)
endif()

include(cmake/BuildTools.cmake)
include(cmake/Warnings.cmake)
include(cmake/Dependencies.cmake)

add_subdirectory(src/engine)

if(GUITARCOMPOSER_BUILD_PLUGIN)
    add_subdirectory(src/plugin)
endif()

if(GUITARCOMPOSER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
