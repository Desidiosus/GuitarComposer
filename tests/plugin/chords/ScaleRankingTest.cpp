// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ScaleRanking.h"

#include "MidiPitches.h"
#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;
using guitarcomposer::progression::Chord;

TEST_CASE("scales are ranked by the chords of the chosen sections", "[scale-ranking]")
{
    const auto session = withSectionIds(
        {.sections = {{.slots = {slot("Am", kCommonTimeBarBeats)}}, {.slots = {slot("G", kCommonTimeBarBeats)}}}});

    CHECK(scaleRankingChords({}, session) == std::vector{chordNamed("Am"), chordNamed("G")});
    CHECK(scaleRankingChords({.sections = {session.sections[1].id}, .recordedChords = std::nullopt}, session) ==
          std::vector{chordNamed("G")});
}

TEST_CASE("scales are ranked by the recorded chords when there are any", "[scale-ranking]")
{
    const auto session = withSectionIds({.sections = {fourChords()}});
    const std::vector recorded{chordNamed("Am"), chordNamed("F")};

    CHECK(scaleRankingChords({.sections = {session.sections[0].id}, .recordedChords = recorded}, session) == recorded);
}

TEST_CASE("the ranking text names the sections the scales fit best", "[scale-ranking]")
{
    CHECK(sectionsRankingText({}) == "Best fit for all sections");
    const std::vector<std::string> names{"Verse", "Chorus"};
    CHECK(sectionsRankingText(names) == "Best fit for Verse, Chorus");
}

TEST_CASE("the ranking text counts the recorded chords", "[scale-ranking]")
{
    const std::vector chords{chordNamed("Am"), chordNamed("F"), chordNamed("C"), chordNamed("G")};
    CHECK(recordedChordsRankingText(chords) == "Best fit for 4 recorded chords");
    CHECK(recordedChordsRankingText(std::span(chords).first(1)) == "Best fit for 1 recorded chord");
}

TEST_CASE("the ranking text tells recorded notes from chords", "[scale-ranking]")
{
    const Chord singleE{.midiNotes = {kE4}};
    const Chord octaveE{.midiNotes = {kE4, kE6}};
    CHECK(recordedChordsRankingText(std::vector{singleE, octaveE}) == "Best fit for 2 recorded notes");
    CHECK(recordedChordsRankingText(std::vector{singleE, chordNamed("C")}) ==
          "Best fit for 2 recorded chords and notes");
    CHECK(recordedChordsRankingText(std::vector{chordNamed("E5")}) == "Best fit for 1 recorded chord");
}
