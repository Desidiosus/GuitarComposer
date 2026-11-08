// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Secondary.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/scales/Degrees.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

std::optional<TwoFive> twoFiveOf(const Scale& scale, const std::int32_t targetDegree, const Stack stack)
{
    return secondaryTwoFive(scale, targetDegree, stack, shippedCatalogue());
}

} // namespace

TEST_CASE("ii-V7 of a minor degree in C major", "[secondary]")
{
    const auto twoFive = twoFiveOf(key(Letter::C, kNatural, "major"), kSupertonic, Stack::Sevenths);
    REQUIRE(twoFive);
    CHECK(twoFive->preDominant == chordOf("Em7"));
    CHECK(twoFive->dominant == chordOf("A7"));
}

TEST_CASE("ii-V7 of the tonic in E minor has a minor ii", "[secondary]")
{
    const auto twoFive = twoFiveOf(key(Letter::E, kNatural, "aeolian"), kTonic, Stack::Sevenths);
    REQUIRE(twoFive);
    CHECK(twoFive->preDominant == chordOf("F#m7"));
    CHECK(twoFive->dominant == chordOf("B7"));
}

TEST_CASE("triad ii-V7 of III in A minor", "[secondary]")
{
    const auto twoFive = twoFiveOf(key(Letter::A, kNatural, "aeolian"), kMediant, Stack::Triads);
    REQUIRE(twoFive);
    CHECK(twoFive->preDominant == chordOf("Dm"));
    CHECK(twoFive->dominant == chordOf("G7"));
}

TEST_CASE("ii-V7 is spelled from the target in a sharp key", "[secondary]")
{
    const auto twoFive = twoFiveOf(key(Letter::B, kNatural, "major"), kMediant, Stack::Sevenths);
    REQUIRE(twoFive);
    CHECK(twoFive->preDominant == chordOf("E#m7"));
    CHECK(twoFive->dominant == chordOf("A#7"));
}

TEST_CASE("ii-V7 is respelled as a pair to avoid double accidentals", "[secondary]")
{
    const auto twoFive = twoFiveOf(key(Letter::C, kSharp, "major"), kMediant, Stack::Sevenths);
    REQUIRE(twoFive);
    CHECK(twoFive->preDominant == chordOf("Gm7"));
    CHECK(twoFive->dominant == chordOf("C7"));
}

TEST_CASE("no ii-V7 for a diminished target", "[secondary]")
{
    CHECK_FALSE(twoFiveOf(key(Letter::C, kNatural, "major"), kLeadingTone, Stack::Sevenths));
}

TEST_CASE("no ii-V7 outside degrees one to seven", "[secondary]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    CHECK_FALSE(twoFiveOf(cMajor, kTonic - 1, Stack::Sevenths));
    CHECK_FALSE(twoFiveOf(cMajor, kLeadingTone + 1, Stack::Sevenths));
}

TEST_CASE("no ii-V7 in a pentatonic scale", "[secondary]")
{
    CHECK_FALSE(twoFiveOf(key(Letter::A, kNatural, "minor-pentatonic"), kTonic, Stack::Sevenths));
}

TEST_CASE("no ii-V7 without a major scale in the catalogue", "[secondary]")
{
    const auto& catalogue = mixolydianOnlyCatalogue();
    const Scale gMixolydian(Note(Letter::G, kNatural), *catalogue.scale("mixolydian"));
    CHECK_FALSE(secondaryTwoFive(gMixolydian, kTonic, Stack::Sevenths, catalogue));
}
