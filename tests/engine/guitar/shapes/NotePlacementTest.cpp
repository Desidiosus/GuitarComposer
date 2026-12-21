// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/NotePlacement.h"

#include "MidiPitches.h"
#include "engine/guitar/instrument/Tuning.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <utility>
#include <vector>

using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

constexpr std::int32_t kLastFret = 22;
constexpr std::int32_t kHandSpan = 4;
constexpr std::int32_t kCapoTwo = 2;
const std::vector kDMajor{kD3, kA3, kD4, kFSharp4};

std::expected<Shape, NoPlacement> placed(const std::vector<std::int32_t>& notes, const std::int32_t capo = 0)
{
    Profile profile;
    profile.capo = capo;
    profile.highestFret = kLastFret;
    profile.maxSpan = kHandSpan;
    return placeNotes(notes, profile);
}

} // namespace

TEST_CASE("D major is placed in the open position", "[note-placement]")
{
    CHECK(placed(kDMajor) == Shape{{kMutedString, kMutedString, 0, 2, 3, 2}});
}

TEST_CASE("with a capo the notes are placed above it", "[note-placement]")
{
    const auto result = placed(kDMajor, kCapoTwo);
    REQUIRE(result.has_value());
    CHECK(*result == Shape{{kMutedString, 3, kMutedString, 0, 1, 0}});
    CHECK(playsExactly(*result, kDMajor, standardTuning(), kCapoTwo));
}

TEST_CASE("the lowest placement within the hand wins over a narrower higher one", "[note-placement]")
{
    CHECK(placed({kD3, kFSharp3, kA3}) == Shape{{kMutedString, 5, 4, 2, kMutedString, kMutedString}});
}

TEST_CASE("the narrowest placement wins when none fits the hand", "[note-placement]")
{
    CHECK(placed({kC3, kDSharp3, kG3, kC4, kDSharp4}) == Shape{{8, 6, 5, 5, 4, kMutedString}});
}

TEST_CASE("a placement wider than the hand is still returned", "[note-placement]")
{
    CHECK(placed({kG2, kCSharp5}) == Shape{{3, kMutedString, kMutedString, kMutedString, kMutedString, 9}});
}

TEST_CASE("a unison takes two strings", "[note-placement]")
{
    CHECK(placed({kB3, kB3}) == Shape{{kMutedString, kMutedString, kMutedString, 4, 0, kMutedString}});
}

TEST_CASE("more notes than strings cannot be placed", "[note-placement]")
{
    const auto result = placed({kE2, kA3, kB3, kC4, kD4, kE4, kGSharp4});
    CHECK(result ==
          std::unexpected(NoPlacement{.problem = PlacementProblem::TooManyNotes, .outOfRangeNote = 0, .conflict = {}}));
}

TEST_CASE("a note below the lowest string cannot be placed", "[note-placement]")
{
    CHECK(placed({kD2, kA3}) ==
          std::unexpected(NoPlacement{.problem = PlacementProblem::TooLow, .outOfRangeNote = kD2, .conflict = {}}));
    CHECK(placed({kE2, kA3}, kCapoTwo) ==
          std::unexpected(NoPlacement{.problem = PlacementProblem::TooLow, .outOfRangeNote = kE2, .conflict = {}}));
}

TEST_CASE("a note past the last fret cannot be placed", "[note-placement]")
{
    CHECK(placed({kE2, kE6}) ==
          std::unexpected(NoPlacement{.problem = PlacementProblem::TooHigh, .outOfRangeNote = kE6, .conflict = {}}));
}

namespace
{

constexpr std::int32_t kLowEString = 0;
constexpr std::int32_t kAString = 1;

NoPlacement sameString(std::vector<std::int32_t> notes, std::vector<std::int32_t> strings)
{
    return {.problem = PlacementProblem::SameString,
            .outOfRangeNote = 0,
            .conflict = {.notes = std::move(notes), .strings = std::move(strings)}};
}

} // namespace

TEST_CASE("two notes that need the same string cannot be placed", "[note-placement]")
{
    CHECK(placed({kE2, kF2}) == std::unexpected(sameString({kE2, kF2}, {kLowEString})));
}

TEST_CASE("a same-string conflict names only the conflicting notes", "[note-placement]")
{
    CHECK(placed({kF2, kD3, kE2, kA3}) == std::unexpected(sameString({kE2, kF2}, {kLowEString})));
}

TEST_CASE("a same-string conflict picks the smallest group", "[note-placement]")
{
    CHECK(placed({kB2, kC3, kCSharp3, kE2, kF2}) == std::unexpected(sameString({kE2, kF2}, {kLowEString})));
}

TEST_CASE("a unison below the A string conflicts with itself", "[note-placement]")
{
    CHECK(placed({kE2, kE2}) == std::unexpected(sameString({kE2, kE2}, {kLowEString})));
}

TEST_CASE("three notes can conflict on two strings", "[note-placement]")
{
    CHECK(placed({kCSharp3, kB2, kC3}) == std::unexpected(sameString({kB2, kC3, kCSharp3}, {kLowEString, kAString})));
}

TEST_CASE("a note between two strings' ranges conflicts on no string", "[note-placement]")
{
    constexpr std::int32_t kShortNeck = 3;
    Profile profile;
    profile.highestFret = kShortNeck;
    CHECK(placeNotes(std::vector{kGSharp2}, profile) == std::unexpected(sameString({kGSharp2}, {})));
}
