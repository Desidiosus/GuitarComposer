// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Voicing.h"

#include "GuitarTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer::guitar;
using namespace testdata;

TEST_CASE("chords play their best guitar shape", "[voicing]")
{
    const auto& catalogue = shippedCatalogue();
    Setup setup;
    const auto [notes, shape] = voiceChord(chordOf("C"), catalogue, setup);
    REQUIRE(shape.has_value());
    CHECK(formatShape(*shape) == "x32010");
    CHECK(notes == std::vector{48, 52, 55, 60, 64});

    setup.profile.capo = 2;
    const auto [notes2, shape2] = voiceChord(chordOf("D"), catalogue, setup);
    REQUIRE(shape2.has_value());
    CHECK(formatShape(*shape2) == "x32010");
    CHECK(notes2 == std::vector{50, 54, 57, 62, 66});
}

TEST_CASE("a chord with no position falls back to block voicing", "[voicing]")
{
    const auto cSharp = chordOf("C#");
    Setup firstFretOnly;
    firstFretOnly.profile.highestFret = 1;
    const auto [notes, shape] = voiceChord(cSharp, shippedCatalogue(), firstFretOnly);
    CHECK_FALSE(shape.has_value());
    CHECK(notes == blockVoicing(cSharp));
}

TEST_CASE("voicing several chords reports the ones without a shape", "[voicing]")
{
    Setup oneFinger;
    oneFinger.profile.maxFingers = 1;
    const auto cSharp = chordOf("C#");
    const auto [notes, unplaced] = voiceChords({chordOf("Em"), cSharp}, shippedCatalogue(), oneFinger);
    CHECK(unplaced == std::vector<std::size_t>{1});
    REQUIRE(notes.size() == 2);
    CHECK(notes[1] == blockVoicing(cSharp));
}
