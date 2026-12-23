// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Voicing.h"

#include "GuitarTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

VoicingSetup knowingCBarre()
{
    VoicingSetup setup;
    setup.library = &shippedShapes();
    setup.known = {standardId(Shape{{kMutedString, 3, 5, 5, 5, 3}})};
    return setup;
}

} // namespace

TEST_CASE("chords play their best guitar shape", "[voicing]")
{
    const auto& catalogue = shippedCatalogue();
    VoicingSetup setup;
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

TEST_CASE("a capo out of range sounds the shape as on the clamped capo", "[voicing]")
{
    VoicingSetup belowNut;
    belowNut.profile.capo = -2;
    const auto [notes, shape] = voiceChord(chordOf("C"), shippedCatalogue(), belowNut);
    REQUIRE(shape.has_value());
    CHECK(formatShape(*shape) == "x32010");
    CHECK(notes == std::vector{48, 52, 55, 60, 64});
}

TEST_CASE("a known shape wins over an easier open shape", "[voicing]")
{
    const auto voiced = voiceChord(chordOf("C"), shippedCatalogue(), knowingCBarre());
    REQUIRE(voiced.shape.has_value());
    CHECK(formatShape(*voiced.shape) == "x35553");
}

TEST_CASE("a known movable shape is used in another key", "[voicing]")
{
    const auto voiced = voiceChord(chordOf("D"), shippedCatalogue(), knowingCBarre());
    REQUIRE(voiced.shape.has_value());
    CHECK(formatShape(*voiced.shape) == "x57775");
}

TEST_CASE("a known movable shape plays only its own chord type", "[voicing]")
{
    VoicingSetup knowingMinorBarre;
    knowingMinorBarre.library = &shippedShapes();
    knowingMinorBarre.known = {standardId(Shape{{kMutedString, 3, 5, 5, 4, 3}})};

    const auto minor = voiceChord(chordOf("Em"), shippedCatalogue(), knowingMinorBarre);
    REQUIRE(minor.shape.has_value());
    CHECK(formatShape(*minor.shape) == "x79987");

    VoicingSetup knowingNothing;
    knowingNothing.library = &shippedShapes();
    CHECK(voiceChord(chordOf("E"), shippedCatalogue(), knowingMinorBarre).shape ==
          voiceChord(chordOf("E"), shippedCatalogue(), knowingNothing).shape);
}

TEST_CASE("a known shape with another bass note is not used", "[voicing]")
{
    VoicingSetup knowingAm7;
    knowingAm7.library = &shippedShapes();
    knowingAm7.known = {standardId(Shape{{kMutedString, 0, 2, 0, 1, 0}})};

    const auto voiced = voiceChord(chordOf("C6"), shippedCatalogue(), knowingAm7);
    REQUIRE(voiced.shape.has_value());
    CHECK(formatShape(*voiced.shape) == "x35555");
}

TEST_CASE("a chord with no playable shape falls back to block voicing", "[voicing]")
{
    const auto cSharp = chordOf("C#");
    VoicingSetup firstFretOnly;
    firstFretOnly.profile.highestFret = 1;
    const auto [notes, shape] = voiceChord(cSharp, shippedCatalogue(), firstFretOnly);
    CHECK_FALSE(shape.has_value());
    CHECK(notes == blockVoicing(cSharp));
}

TEST_CASE("voicing several chords reports the ones without a shape", "[voicing]")
{
    VoicingSetup oneFinger;
    oneFinger.profile.maxFingers = 1;
    const auto cSharp = chordOf("C#");
    const auto [notes, unvoiced] = voiceChords({chordOf("Em"), cSharp}, shippedCatalogue(), oneFinger);
    CHECK(unvoiced == std::vector<std::size_t>{1});
    REQUIRE(notes.size() == 2);
    CHECK(notes[1] == blockVoicing(cSharp));
}

TEST_CASE("the closest candidate shares the played bass note", "[voicing]")
{
    const std::vector<std::vector<std::int32_t>> candidates{{40, 47, 52}, {45, 52, 57}};

    CHECK(closestCandidate(candidates, std::vector{45, 52}) == 1);
}

TEST_CASE("the closest candidate shares the most played notes", "[voicing]")
{
    const std::vector<std::vector<std::int32_t>> candidates{{48, 55, 64}, {48, 52, 55, 60}};

    CHECK(closestCandidate(candidates, std::vector{48, 52, 60}) == 1);
}

TEST_CASE("the closest candidate sits nearest the played notes", "[voicing]")
{
    const std::vector<std::vector<std::int32_t>> candidates{{48, 60, 79}, {48, 53, 65}};

    CHECK(closestCandidate(candidates, std::vector{48, 52, 64}) == 1);
}

TEST_CASE("equally close candidates keep their ranking order", "[voicing]")
{
    const std::vector<std::vector<std::int32_t>> candidates{{48, 52, 55}, {48, 52, 55}};

    CHECK(closestCandidate(candidates, std::vector{48, 52, 55}) == 0);
}

TEST_CASE("a playable voicing comes back as played", "[voicing]")
{
    const std::vector<std::int32_t> barreC{48, 55, 60, 64, 67, 72};

    const auto voiced = closestVoicing(chordOf("C"), barreC, shippedCatalogue(), VoicingSetup{});

    REQUIRE(voiced.has_value());
    REQUIRE(voiced->shape.has_value());
    CHECK(voiced->notes == barreC);
}

TEST_CASE("a shapeless chord has no closest voicing", "[voicing]")
{
    VoicingSetup openStringsOnly;
    openStringsOnly.profile.highestFret = 0;

    CHECK_FALSE(closestVoicing(chordOf("C#"), std::vector{53, 56, 61}, shippedCatalogue(), openStringsOnly));
}
