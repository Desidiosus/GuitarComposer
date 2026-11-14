// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/NotePlacement.h"

#include "MidiPitches.h"
#include "engine/guitar/instrument/Tuning.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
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
    CHECK(result == std::unexpected(NoPlacement{.problem = PlacementProblem::TooManyNotes, .midi = 0}));
}

TEST_CASE("a note below the lowest string cannot be placed", "[note-placement]")
{
    CHECK(placed({kD2, kA3}) == std::unexpected(NoPlacement{.problem = PlacementProblem::TooLow, .midi = kD2}));
    CHECK(placed({kE2, kA3}, kCapoTwo) ==
          std::unexpected(NoPlacement{.problem = PlacementProblem::TooLow, .midi = kE2}));
}

TEST_CASE("a note past the last fret cannot be placed", "[note-placement]")
{
    CHECK(placed({kE2, kE6}) == std::unexpected(NoPlacement{.problem = PlacementProblem::TooHigh, .midi = kE6}));
}

TEST_CASE("two notes that need the same string cannot be placed", "[note-placement]")
{
    CHECK(placed({kE2, kF2}) == std::unexpected(NoPlacement{.problem = PlacementProblem::SameString, .midi = 0}));
}
