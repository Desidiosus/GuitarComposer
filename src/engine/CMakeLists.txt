# SPDX-License-Identifier: GPL-3.0-or-later
add_library(guitarcomposer_engine STATIC
        theory/Note.cpp
        theory/Interval.cpp
        theory/Pitch.cpp
        theory/PitchClassSet.cpp
        theory/Catalogue.cpp
        theory/ChordTones.cpp
        theory/Scale.cpp
        theory/Chord.cpp
        theory/Spelling.cpp
        theory/ChordParser.cpp
        theory/ChordGroups.cpp
        theory/Harte.cpp
        theory/Naming.cpp
        theory/Roman.cpp
        theory/Diatonic.cpp
        theory/Secondary.cpp
        theory/Suggest.cpp
        theory/Transposition.cpp
        theory/ScaleFinder.cpp
        analysis/Meter.cpp
        analysis/ChordGrouping.cpp
        sketch/Repeat.cpp
        sketch/Section.cpp
        sketch/SketchChord.cpp
        sketch/Sketch.cpp
        sketch/History.cpp
        sketch/Unroll.cpp
        guitar/Tuning.cpp
        guitar/TuningCatalogue.cpp
        guitar/Profile.cpp
        guitar/Shape.cpp
        guitar/Fingering.cpp
        guitar/ShapeLibrary.cpp
        guitar/CommonShapes.cpp
        guitar/ChordLibrary.cpp
        guitar/Ranking.cpp
        guitar/ShapeGenerator.cpp
        guitar/CapoSuggestion.cpp
        guitar/Voicing.cpp)

target_include_directories(guitarcomposer_engine PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_features(guitarcomposer_engine PUBLIC cxx_std_23)
# Linked into the plugin's shared libraries (VST3, LV2, CLAP).
set_target_properties(guitarcomposer_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(guitarcomposer_engine PRIVATE nlohmann_json::nlohmann_json)
guitarcomposer_enable_warnings(guitarcomposer_engine)
