# SPDX-License-Identifier: GPL-3.0-or-later
include(FetchContent)

FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(nlohmann_json)

if(GUITARCOMPOSER_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.16.0
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL)
    set(CATCH_CONFIG_CONSOLE_WIDTH 300 CACHE STRING "")
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

if(GUITARCOMPOSER_BUILD_PLUGIN)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE
        PATCH_COMMAND git checkout -- .
        COMMAND git apply ${PROJECT_SOURCE_DIR}/patches/juce-9.0.7-linux-external-drag.patch
                ${PROJECT_SOURCE_DIR}/patches/juce-9.0.7-linux-xwayland-resize.patch
                ${PROJECT_SOURCE_DIR}/patches/juce-9.0.7-linux-size-hints.patch
                ${PROJECT_SOURCE_DIR}/patches/juce-9.0.7-lv2-time-port.patch
        UPDATE_DISCONNECTED TRUE)

    # No tagged release supports JUCE 9, so this pins a commit on main. SYSTEM keeps -Werror from
    # failing on warnings in its headers.
    FetchContent_Declare(clap_juce_extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG 3837f4a6ed2ab0ba46aba69ae5b7041c7c64ce74
        GIT_SUBMODULES_RECURSE TRUE
        EXCLUDE_FROM_ALL
        SYSTEM)

    FetchContent_MakeAvailable(juce clap_juce_extensions)
endif()
