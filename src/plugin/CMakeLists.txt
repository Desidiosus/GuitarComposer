# SPDX-License-Identifier: GPL-3.0-or-later
set(plugin_formats Standalone VST3)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND plugin_formats LV2)
endif()

juce_add_plugin(GuitarComposer
    COMPANY_NAME "GuitarComposer"
    COMPANY_WEBSITE "https://github.com/Desidiosus/GuitarComposer"
    PRODUCT_NAME "GuitarComposer"
    PLUGIN_MANUFACTURER_CODE Gcmp
    PLUGIN_CODE Gcmp
    FORMATS ${plugin_formats}
    LV2URI "https://github.com/Desidiosus/GuitarComposer"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${GUITARCOMPOSER_COPY_PLUGINS})

clap_juce_extensions_plugin(TARGET GuitarComposer
    CLAP_ID "io.github.desidiosus.guitarcomposer"
    CLAP_FEATURES instrument note-effect)
add_dependencies(GuitarComposer_All GuitarComposer_CLAP)

juce_add_binary_data(guitarcomposer_data
    SOURCES
        ${PROJECT_SOURCE_DIR}/data/theory/chords.json
        ${PROJECT_SOURCE_DIR}/data/theory/scales.json
        ${PROJECT_SOURCE_DIR}/data/guitar/tunings.json
        ${PROJECT_SOURCE_DIR}/data/guitar/shapes.json
        ${PROJECT_SOURCE_DIR}/data/guitar/common-shapes.json
        ${PROJECT_SOURCE_DIR}/data/fonts/MPLUS1p-Regular.ttf
        ${PROJECT_SOURCE_DIR}/data/fonts/MPLUS1p-Medium.ttf
        ${PROJECT_SOURCE_DIR}/data/fonts/MPLUS1p-Bold.ttf
        ${PROJECT_SOURCE_DIR}/data/icons/check.svg
        ${PROJECT_SOURCE_DIR}/data/icons/close.svg
        ${PROJECT_SOURCE_DIR}/data/icons/delete.svg
        ${PROJECT_SOURCE_DIR}/data/icons/edit.svg
        ${PROJECT_SOURCE_DIR}/data/icons/expand_more.svg
        ${PROJECT_SOURCE_DIR}/data/icons/menu.svg
        ${PROJECT_SOURCE_DIR}/data/icons/settings.svg
        ${PROJECT_SOURCE_DIR}/data/icons/undo.svg
        ${PROJECT_SOURCE_DIR}/data/icons/redo.svg
        ${PROJECT_SOURCE_DIR}/data/icons/star.svg
        ${PROJECT_SOURCE_DIR}/data/icons/star_filled.svg
        ${PROJECT_SOURCE_DIR}/data/icons/play_arrow.svg
        ${PROJECT_SOURCE_DIR}/data/icons/chevron_left.svg
        ${PROJECT_SOURCE_DIR}/data/icons/chevron_right.svg
        ${PROJECT_SOURCE_DIR}/data/icons/block.svg
        ${PROJECT_SOURCE_DIR}/data/icons/north_east.svg
        ${PROJECT_SOURCE_DIR}/data/icons/stop.svg
        ${PROJECT_SOURCE_DIR}/data/icons/repeat.svg
        ${PROJECT_SOURCE_DIR}/data/icons/repeat_on.svg
        ${PROJECT_SOURCE_DIR}/data/icons/repeat_sign.svg
        ${PROJECT_SOURCE_DIR}/data/icons/priority_high.svg
        ${PROJECT_SOURCE_DIR}/data/icons/volume_up.svg
        ${PROJECT_SOURCE_DIR}/data/icons/volume_off.svg
        ${PROJECT_SOURCE_DIR}/data/icons/sync.svg
        ${PROJECT_SOURCE_DIR}/data/icons/sync_disabled.svg
        ${PROJECT_SOURCE_DIR}/data/icons/lightbulb_2.svg
        ${PROJECT_SOURCE_DIR}/data/icons/add.svg
        ${PROJECT_SOURCE_DIR}/data/icons/remove.svg
        ${PROJECT_SOURCE_DIR}/data/icons/unfold_more.svg
        ${PROJECT_SOURCE_DIR}/data/icons/fiber_manual_record.svg)

target_sources(GuitarComposer PRIVATE
    midi/ClipExport.cpp
    midi/HeldNotes.cpp
    midi/MidiRecorder.cpp
    midi/MidiClip.cpp
    midi/MidiFileImport.cpp
    midi/SectionClip.cpp
    midi/MidiImport.cpp
    audio/PreviewSynth.cpp
    audio/AuditionPlayer.cpp
    audio/RawSignature.cpp
    audio/TransportText.cpp
    audio/NoteMerge.cpp
    audio/Playback.cpp
    audio/SectionPlayer.cpp
    audio/SectionTimeline.cpp
    audio/SectionTransport.cpp
    audio/SoundingNotes.cpp
    state/SavedProject.cpp
    state/SessionState.cpp
    state/InstrumentState.cpp
    settings/UserSettings.cpp
    settings/UserSettingsFile.cpp
    settings/SharedUserSettings.cpp
    settings/WindowSizing.cpp
    guitar/FretboardLayout.cpp
    guitar/FretboardNotes.cpp
    guitar/CommonShapeLists.cpp
    chords/ChordText.cpp
    chords/ChordSelection.cpp
    chords/RepeatHint.cpp
    chords/ChordPlacement.cpp
    chords/ScaleChips.cpp
    chords/ChordVariants.cpp
    chords/Suggestions.cpp
    chords/ScaleChordType.cpp
    chords/ScaleFit.cpp
    chords/ChordRowLayout.cpp
    chords/PlayheadFollower.cpp
    chords/ChordBlockFit.cpp
    chords/TabRowLayout.cpp
    chords/ChipRowLayout.cpp
    state/ProjectStore.cpp
    chords/SectionSelection.cpp
    chords/ScaleRanking.cpp
    chords/ScaleText.cpp
    chords/ScaleRows.cpp
    chords/RecordedChords.cpp
    chords/ChordsViewState.cpp
    chords/ChordsController.cpp
    chords/ShapeList.cpp
    EmbeddedData.cpp
    PendingSectionEdit.cpp
    PluginProcessor.cpp
    ui/LookAndFeel.cpp
    ui/Palette.cpp
    ui/MenuLook.cpp
    ui/FieldLook.cpp
    ui/Depth.cpp
    ui/Theme.cpp
    ui/Hint.cpp
    ui/ClipDrag.cpp
    ui/components/IconButton.cpp
    ui/components/SettingsButton.cpp
    ui/components/TextLink.cpp
    ui/components/StepperField.cpp
    ui/components/WordButton.cpp
    ui/components/HeaderMenuButton.cpp
    ui/components/RecordButton.cpp
    ui/components/TopBar.cpp
    ui/components/TypedField.cpp
    ui/components/StatusBar.cpp
    ui/components/ModalPopup.cpp
    ui/components/ConfirmPopup.cpp
    ui/components/SegmentedChoice.cpp
    ui/components/SwatchMenu.cpp
    ui/components/SearchField.cpp
    ui/components/NumberField.cpp
    ui/components/Switch.cpp
    ui/components/NumberStepper.cpp
    ui/components/NumeralPaint.cpp
    ui/components/FretRangeChoice.cpp
    ui/components/CheckRow.cpp
    ui/components/DifficultyChecks.cpp
    ui/components/WindowSizeChoice.cpp
    ui/components/CapoMenu.cpp
    ui/components/ChordDiagram.cpp
    ui/components/ErrorPopup.cpp
    ui/components/SiblingShadow.cpp
    ui/components/FieldPopup.cpp
    ui/components/PopupArrowPath.cpp
    ui/components/HoverScrollViewport.cpp
    ui/components/TabFace.cpp
    ui/components/ToolbarLabel.cpp
    ui/fretboard/EditCursors.cpp
    ui/fretboard/FretboardBoard.cpp
    ui/fretboard/TuningAndCapo.cpp
    ui/fretboard/NoteNameGlyphs.cpp
    ui/fretboard/FretboardView.cpp
    ui/chords/ChordColours.cpp
    ui/chords/ChordField.cpp
    ui/chords/ChordRow.cpp
    ui/chords/ChordRowCommands.cpp
    ui/chords/ChordRowDrop.cpp
    ui/chords/ChordRowPaint.cpp
    ui/chords/ChordRowRepeat.cpp
    ui/chords/RepeatCount.cpp
    ui/chords/SectionTabs.cpp
    ui/chords/SectionEditor.cpp
    ui/chords/SectionDragButton.cpp
    ui/chords/PlaybackButtons.cpp
    ui/chords/ChordCards.cpp
    ui/chords/ChordDrag.cpp
    ui/chords/NextChordPopup.cpp
    ui/chords/ChordIdeas.cpp
    ui/chords/ScaleBar.cpp
    ui/chords/EditChordPanel.cpp
    ui/chords/ChordEditor.cpp
    ui/chords/ShapesPopup.cpp
    ui/chords/ScalesPanel.cpp
    ui/chords/RectangleDrag.cpp
    ui/chords/RecordPanel.cpp
    ui/chords/RecordingEditor.cpp
    ui/chords/RecordingSettingsRows.cpp
    ui/chords/WorkAreaPanel.cpp
    ui/chords/ScaleChoices.cpp
    ui/AuditionHandle.cpp
    ui/chords/RoleButton.cpp
    ui/chords/RoleColours.cpp
    ui/chords/MoodPicker.cpp
    ui/MidiImporter.cpp
    ui/ChordsView.cpp
    ui/library/CardGridView.cpp
    ui/library/LibraryFilters.cpp
    ui/library/ChordGroupMenu.cpp
    ui/library/ChordLibraryView.cpp
    ui/settings/SettingRow.cpp
    ui/settings/SettingsPage.cpp
    ui/settings/GeneralSettingsPage.cpp
    ui/settings/GuitarSettingsPage.cpp
    ui/settings/SettingsPopup.cpp
    ui/MainEditor.cpp)

if(GUITARCOMPOSER_BUILD_LAB)
    target_sources(GuitarComposer PRIVATE
        lab/LabSettings.cpp
        lab/LabTab.cpp
        lab/ResultActions.cpp
        lab/NotesTab.cpp
        lab/ChordTab.cpp
        lab/NameNotesTab.cpp
        lab/KeyPicker.cpp
        lab/ScaleTab.cpp
        lab/ScaleList.cpp
        lab/ScaleFinderTab.cpp
        lab/RomanTab.cpp
        lab/TransformTab.cpp
        lab/DetectTab.cpp
        lab/LabInstrumentBar.cpp
        lab/ShapesTab.cpp
        lab/LabView.cpp)
endif()

target_include_directories(GuitarComposer PRIVATE ${PROJECT_SOURCE_DIR}/src)

target_compile_definitions(GuitarComposer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_compile_definitions(GuitarComposer PRIVATE GUITARCOMPOSER_LAB=$<BOOL:${GUITARCOMPOSER_BUILD_LAB}>)

target_link_libraries(GuitarComposer
    PRIVATE
        guitarcomposer_engine
        guitarcomposer_data
        nlohmann_json::nlohmann_json
        juce::juce_audio_utils
        clap_juce_extensions
    PUBLIC
        juce::juce_recommended_config_flags)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(GuitarComposer PUBLIC $<$<CONFIG:Release>:-flto>)
    target_link_libraries(GuitarComposer PUBLIC $<$<CONFIG:Release>:-flto=auto>)
else()
    target_link_libraries(GuitarComposer PUBLIC juce::juce_recommended_lto_flags)
endif()

guitarcomposer_enable_plugin_warnings(GuitarComposer)
