# SPDX-License-Identifier: GPL-3.0-or-later
juce_add_console_app(guitarcomposer_plugin_tests PRODUCT_NAME "GuitarComposer Plugin Tests")

target_sources(guitarcomposer_plugin_tests PRIVATE
        AuditionPlayerTest.cpp
        ClipExportTest.cpp
        MidiClipTest.cpp
        PluginStateTest.cpp
        PreviewSynthTest.cpp
        VoicingTest.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/AuditionPlayer.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/ClipExport.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/MidiClip.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/PluginState.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/PreviewSynth.cpp)

target_include_directories(guitarcomposer_plugin_tests PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(guitarcomposer_plugin_tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(guitarcomposer_plugin_tests PRIVATE
        guitarcomposer_engine
        juce::juce_audio_basics
        juce::juce_data_structures
        juce::juce_recommended_config_flags
        Catch2::Catch2WithMain)
guitarcomposer_enable_plugin_warnings(guitarcomposer_plugin_tests)

include(Catch)
catch_discover_tests(guitarcomposer_plugin_tests)
