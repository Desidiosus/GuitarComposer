# SPDX-License-Identifier: GPL-3.0-or-later
add_executable(guitarcomposer_engine_tests
        NoteTest.cpp
        IntervalTest.cpp
        PitchTest.cpp
        PitchClassSetTest.cpp
        ChordTonesTest.cpp
        CatalogueTest.cpp
        ChordGroupsTest.cpp
        ScaleTest.cpp
        ChordTest.cpp
        SpellingTest.cpp
        ChordParserTest.cpp
        HarteTest.cpp
        TestData.cpp
        RomanTest.cpp
        DiatonicTest.cpp
        SecondaryTest.cpp
        SuggestTest.cpp
        TranspositionTest.cpp
        ScaleFinderTest.cpp
        MeterTest.cpp
        ChordGroupingTest.cpp
        RepeatTest.cpp
        SectionTest.cpp
        SketchTest.cpp
        HistoryTest.cpp
        SketchChordTest.cpp
        UnrollTest.cpp
        NamingTest.cpp
        GoldensTest.cpp
        TuningTest.cpp
        ShapeTest.cpp
        FingeringTest.cpp
        ShapeLibraryTest.cpp
        CommonShapesTest.cpp
        ChordLibraryTest.cpp
        ShapeGeneratorTest.cpp
        CapoSuggestionTest.cpp
        VoicingTest.cpp)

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
