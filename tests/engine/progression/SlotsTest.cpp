// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

TEST_CASE("slot lengths a rounding error apart are equal", "[slots]")
{
    constexpr double kTenth = 0.1;
    constexpr double kFifth = 0.2;
    constexpr double kSum = 0.3;
    CHECK(noChord(kTenth + kFifth) == noChord(kSum));
    CHECK_FALSE(noChord(kSum) == noChord(kFifth));
}

TEST_CASE("a section of 64 one-bar chords is full", "[slots]")
{
    CHECK(isFull(oneBarChords(kBarsInFullSection), kCommonTime));
    CHECK_FALSE(isFull(oneBarChords(kBarsInFullSection - 1), kCommonTime));
}

TEST_CASE("a section holds 256 quarter-note chords before it is full", "[slots]")
{
    auto section = fullSection();
    CHECK(isFull(section, kCommonTime));

    section.slots.pop_back();
    CHECK_FALSE(isFull(section, kCommonTime));
}

TEST_CASE("bars count in each of the section's time signatures", "[slots]")
{
    constexpr double kFourFourBeats = 32 * kCommonTimeBarBeats;
    constexpr double kThreeFourBeats = 32 * 3.0;
    const Section section{.meter = theory::Meter{.changes = {{.startBeats = kFourFourBeats, .numerator = 3}}}};

    CHECK(maxLengthInBeats(section, kCommonTime) == kFourFourBeats + kThreeFourBeats);
}

TEST_CASE("a shorter time signature can leave a section past bar 64", "[slots]")
{
    const auto section = oneBarChords(kBarsInFullSection);

    CHECK_FALSE(isPastMaxLength(section, kCommonTime));
    CHECK(isPastMaxLength(section, kTwoFour));
    CHECK(isFull(section, kTwoFour));
}
