# SPDX-License-Identifier: GPL-3.0-or-later
add_library(guitarcomposer_engine STATIC
        theory/pitch/Note.cpp
        theory/pitch/Interval.cpp
        theory/pitch/Pitch.cpp
        theory/pitch/PitchClassSet.cpp
        theory/Catalogue.cpp
        theory/chords/ChordTones.cpp
        theory/scales/Scale.cpp
        theory/chords/Chord.cpp
        theory/Spelling.cpp
        theory/chords/ChordParser.cpp
        theory/chords/ChordGroups.cpp
        theory/chords/TriadsAndSevenths.cpp
        theory/chords/Harte.cpp
        theory/chords/Naming.cpp
        theory/chords/SymbolSuffix.cpp
        theory/harmony/Roman.cpp
        theory/harmony/Diatonic.cpp
        theory/harmony/Secondary.cpp
        theory/harmony/Suggest.cpp
        theory/Transposition.cpp
        theory/scales/ScaleFinder.cpp
        theory/time/Meter.cpp
        analysis/ChordGrouping.cpp
        analysis/MelodyFilter.cpp
        analysis/SoundingNotes.cpp
        progression/Repeat.cpp
        session/Section.cpp
        progression/ChordSlot.cpp
        progression/Slots.cpp
        progression/SectionEdit.cpp
        progression/Chord.cpp
        session/Session.cpp
        session/History.cpp
        progression/Unroll.cpp
        progression/Import.cpp
        session/Moods.cpp
        session/Recording.cpp
        session/SongScale.cpp
        guitar/instrument/Tuning.cpp
        guitar/instrument/TuningCatalogue.cpp
        guitar/instrument/Profile.cpp
        guitar/shapes/Shape.cpp
        guitar/shapes/Fingering.cpp
        guitar/shapes/NotePlacement.cpp
        guitar/shapes/ShapeLibrary.cpp
        guitar/CommonShapes.cpp
        guitar/ChordLibrary.cpp
        guitar/ChordShapes.cpp
        guitar/shapes/Ranking.cpp
        guitar/shapes/ShapeGenerator.cpp
        guitar/CapoSuggestion.cpp
        guitar/Voicing.cpp)

target_include_directories(guitarcomposer_engine PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_features(guitarcomposer_engine PUBLIC cxx_std_23)
# Linked into the plugin's shared libraries (VST3, LV2, CLAP).
set_target_properties(guitarcomposer_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(guitarcomposer_engine PRIVATE nlohmann_json::nlohmann_json)
guitarcomposer_enable_warnings(guitarcomposer_engine)
