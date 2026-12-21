# SPDX-License-Identifier: GPL-3.0-or-later
juce_add_console_app(guitarcomposer_plugin_tests PRODUCT_NAME "GuitarComposer Plugin Tests")

target_sources(guitarcomposer_plugin_tests PRIVATE
        audio/AuditionPlayerTest.cpp
        audio/HostMeterTest.cpp
        audio/InternalTransportTest.cpp
        audio/NoteMergeTest.cpp
        audio/SectionPlayerTest.cpp
        audio/SectionTimelineTest.cpp
        audio/SectionTransportTest.cpp
        audio/SoundingNotesTest.cpp
        midi/ClipExportTest.cpp
        midi/HeldNotesTest.cpp
        midi/MidiRecorderTest.cpp
        guitar/FretboardLayoutTest.cpp
        guitar/FretboardNotesTest.cpp
        midi/MidiClipTest.cpp
        midi/MidiFileImportTest.cpp
        state/PluginStateTest.cpp
        state/SessionStateTest.cpp
        state/StateValuesTest.cpp
        audio/PreviewSynthTest.cpp
        state/InstrumentStateTest.cpp
        ui/library/CardGridLayoutTest.cpp
        ui/components/DiagramLayoutTest.cpp
        ui/components/SegmentLayoutTest.cpp
        ui/components/PopupPlacementTest.cpp
        ui/PixelGridTest.cpp
        ui/ChordsViewLayoutTest.cpp
        settings/UserSettingsTest.cpp
        settings/UserSettingsFileTest.cpp
        settings/WindowSizingTest.cpp
        chords/ChordTextTest.cpp
        chords/ChordSelectionTest.cpp
        chords/RepeatHintTest.cpp
        chords/ChordPlacementTest.cpp
        chords/ScaleChipsTest.cpp
        chords/SuggestionsTest.cpp
        chords/ScaleChordTypeTest.cpp
        chords/ChordRowLayoutTest.cpp
        chords/ChordBlockFitTest.cpp
        chords/TabRowLayoutTest.cpp
        chords/ChipRowLayoutTest.cpp
        state/ProjectTest.cpp
        chords/SectionSelectionTest.cpp
        chords/ScaleTextTest.cpp
        chords/ScaleRowsTest.cpp
        chords/RecordedChordsTest.cpp
        midi/ScaleRunTest.cpp
        midi/SectionClipTest.cpp
        midi/MidiImportTest.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/AuditionPlayer.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/HostMeter.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/InternalTransport.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/NoteMerge.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/SectionPlayer.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/SectionTimeline.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/SectionTransport.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/SoundingNotes.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/ClipExport.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/HeldNotes.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/MidiRecorder.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/guitar/FretboardLayout.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/guitar/FretboardNotes.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/MidiClip.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/MidiFileImport.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/SectionClip.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/midi/MidiImport.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/state/PluginState.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/state/SessionState.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/state/InstrumentState.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/audio/PreviewSynth.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/settings/UserSettings.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/settings/UserSettingsFile.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/settings/WindowSizing.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ChordText.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ChordSelection.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/RepeatHint.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ChordPlacement.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ScaleChips.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/Suggestions.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ScaleChordType.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ScaleFit.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ChordRowLayout.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ChordBlockFit.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/TabRowLayout.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ChipRowLayout.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/state/Project.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/SectionSelection.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ScaleText.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/ScaleRows.cpp
        ${PROJECT_SOURCE_DIR}/src/plugin/chords/RecordedChords.cpp)

if(GUITARCOMPOSER_BUILD_LAB)
    target_sources(guitarcomposer_plugin_tests PRIVATE
            lab/VoicingTest.cpp
            lab/LabSettingsTest.cpp
            ${PROJECT_SOURCE_DIR}/src/plugin/lab/LabSettings.cpp)
endif()

target_include_directories(guitarcomposer_plugin_tests PRIVATE ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/tests/engine)
target_compile_definitions(guitarcomposer_plugin_tests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        GUITARCOMPOSER_DATA_DIR="${PROJECT_SOURCE_DIR}/data/theory"
        GUITARCOMPOSER_GUITAR_DATA_DIR="${PROJECT_SOURCE_DIR}/data/guitar")
target_link_libraries(guitarcomposer_plugin_tests PRIVATE
        guitarcomposer_engine
        juce::juce_audio_basics
        juce::juce_data_structures
        nlohmann_json::nlohmann_json
        juce::juce_recommended_config_flags
        Catch2::Catch2WithMain)
guitarcomposer_enable_plugin_warnings(guitarcomposer_plugin_tests)

include(Catch)
catch_discover_tests(guitarcomposer_plugin_tests)
