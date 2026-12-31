# SPDX-License-Identifier: GPL-3.0-or-later
add_executable(guitarcomposer_engine_tests
        theory/pitch/NoteTest.cpp
        theory/pitch/IntervalTest.cpp
        theory/pitch/PitchTest.cpp
        theory/pitch/PitchClassSetTest.cpp
        theory/chords/ChordTonesTest.cpp
        theory/CatalogueTest.cpp
        theory/chords/ChordGroupsTest.cpp
        theory/scales/ScaleTest.cpp
        theory/chords/ChordTest.cpp
        theory/SpellingTest.cpp
        theory/chords/ChordParserTest.cpp
        theory/chords/HarteTest.cpp
        TestData.cpp
        theory/harmony/RomanTest.cpp
        theory/harmony/DiatonicTest.cpp
        theory/harmony/SecondaryTest.cpp
        theory/harmony/SuggestTest.cpp
        theory/TranspositionTest.cpp
        theory/scales/ScaleFinderTest.cpp
        math/FloatCompareTest.cpp
        theory/time/MeterTest.cpp
        analysis/ChordGroupingTest.cpp
        progression/RepeatTest.cpp
        progression/SlotsTest.cpp
        progression/SectionEditTest.cpp
        progression/SlotDropTest.cpp
        progression/SlotResizeTest.cpp
        session/SectionTest.cpp
        session/SessionTest.cpp
        session/HistoryTest.cpp
        progression/ChordTest.cpp
        progression/UnrollTest.cpp
        progression/ImportTest.cpp
        session/MoodsTest.cpp
        session/RecordingTest.cpp
        session/SongScaleTest.cpp
        theory/chords/NamingTest.cpp
        theory/GoldensTest.cpp
        guitar/instrument/TuningTest.cpp
        guitar/instrument/DifficultySetTest.cpp
        guitar/shapes/ShapeTest.cpp
        guitar/shapes/FingeringTest.cpp
        guitar/shapes/NotePlacementTest.cpp
        guitar/shapes/ShapeLibraryTest.cpp
        guitar/CommonShapesTest.cpp
        guitar/ChordLibraryTest.cpp
        guitar/ChordShapesTest.cpp
        guitar/shapes/ShapeGeneratorTest.cpp
        guitar/CapoSuggestionTest.cpp
        guitar/VoicingTest.cpp)

target_include_directories(guitarcomposer_engine_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(guitarcomposer_engine_tests PRIVATE
        guitarcomposer_engine
        nlohmann_json::nlohmann_json
        Catch2::Catch2WithMain)
target_compile_definitions(guitarcomposer_engine_tests PRIVATE
        GUITARCOMPOSER_DATA_DIR="${PROJECT_SOURCE_DIR}/data/theory"
        GUITARCOMPOSER_GUITAR_DATA_DIR="${PROJECT_SOURCE_DIR}/data/guitar"
        GUITARCOMPOSER_FIXTURES_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures")
guitarcomposer_enable_warnings(guitarcomposer_engine_tests)

include(Catch)
catch_discover_tests(guitarcomposer_engine_tests)
