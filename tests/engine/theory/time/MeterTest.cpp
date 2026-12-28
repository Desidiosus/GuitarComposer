// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/time/Meter.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <limits>
#include <utility>

using namespace guitarcomposer::theory;

TEST_CASE("a meter without time signatures counts 4/4 bars", "[meter]")
{
    const Meter meter;

    CHECK(barPosition(meter, 0.0) == BarPosition{.bar = 1, .beatInBar = 1.0});
    CHECK(barPosition(meter, 3.0) == BarPosition{.bar = 1, .beatInBar = 4.0});
    CHECK(barPosition(meter, 5.5) == BarPosition{.bar = 2, .beatInBar = 2.5});
}

TEST_CASE("beats count in the time signature's note value", "[meter]")
{
    const Meter meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};

    CHECK(barPosition(meter, 1.5) == BarPosition{.bar = 1, .beatInBar = 4.0});
    CHECK(barPosition(meter, 3.0) == BarPosition{.bar = 2, .beatInBar = 1.0});
}

TEST_CASE("bars keep counting across a time signature change", "[meter]")
{
    const Meter meter{.changes = {{.startBeats = 8.0, .numerator = 3, .denominator = 4}}};

    CHECK(barPosition(meter, 7.0) == BarPosition{.bar = 2, .beatInBar = 4.0});
    CHECK(barPosition(meter, 8.0) == BarPosition{.bar = 3, .beatInBar = 1.0});
    CHECK(barPosition(meter, 11.0) == BarPosition{.bar = 4, .beatInBar = 1.0});
}

TEST_CASE("a changed time signature replaces the ones from there on", "[meter]")
{
    const TimeSignature threeFour{.startBeats = 4.0, .numerator = 3};
    Meter meter{.changes = {{.startBeats = 0.0}, {.startBeats = 4.0, .numerator = 5}, {.startBeats = 9.0}}};

    changeSignature(meter, threeFour);

    CHECK(meter == Meter{.changes = {{.startBeats = 0.0}, threeFour}});
}

TEST_CASE("a time signature change in mid-bar starts a new bar", "[meter]")
{
    const Meter meter{.changes = {{.startBeats = 6.0, .numerator = 3, .denominator = 4}}};

    CHECK(barPosition(meter, 5.0) == BarPosition{.bar = 2, .beatInBar = 2.0});
    CHECK(barPosition(meter, 6.0) == BarPosition{.bar = 3, .beatInBar = 1.0});
}

TEST_CASE("a bar starts where its time signature's bars line up", "[meter]")
{
    const Meter meter{.changes = {{.startBeats = 6.0, .numerator = 3, .denominator = 4}}};

    CHECK(barStartAt(meter, 5.0).beats == 4.0);
    const auto afterChange = barStartAt(meter, 10.5);
    CHECK(afterChange.bar == 4);
    CHECK(afterChange.beats == 9.0);
}

TEST_CASE("a bar number finds its start across time signature changes", "[meter]")
{
    const Meter meter{.changes = {{.startBeats = 6.0, .numerator = 3, .denominator = 4}}};

    CHECK(barStartBeats(meter, 1) == 0.0);
    CHECK(barStartBeats(meter, 2) == 4.0);
    CHECK(barStartBeats(meter, 3) == 6.0);
    CHECK(barStartBeats(meter, 5) == 12.0);
}

TEST_CASE("the time signature at a beat is the last change before it", "[meter]")
{
    constexpr TimeSignature kThreeFour{.startBeats = 8.0, .numerator = 3, .denominator = 4};
    const Meter meter{.changes = {kThreeFour}};

    CHECK(signatureAt(meter, 7.0) == TimeSignature{});
    CHECK(signatureAt(meter, 8.0) == kThreeFour);
    CHECK(signatureAt(meter, 20.0) == kThreeFour);
}

TEST_CASE("a bar lasts its beats counted in quarter notes", "[meter]")
{
    CHECK(barLengthInBeats(TimeSignature{}) == 4.0);
    CHECK(barLengthInBeats({.startBeats = 0.0, .numerator = 6, .denominator = 8}) == 3.0);
    CHECK(barLengthInBeats({.startBeats = 0.0, .numerator = 7, .denominator = 8}) == 3.5);
    CHECK(barLengthInBeats({.startBeats = 0.0, .numerator = 2, .denominator = 2}) == 4.0);
}

TEST_CASE("a meter is valid only with ascending positive signatures", "[meter]")
{
    CHECK(isValid(Meter{}));
    CHECK(isValid(Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}, {.startBeats = 6.0}}}));
    CHECK_FALSE(isValid(Meter{.changes = {{.startBeats = 4.0}, {.startBeats = 4.0}}}));
    CHECK_FALSE(isValid(Meter{.changes = {{.startBeats = -1.0}}}));
    CHECK_FALSE(isValid(Meter{.changes = {{.startBeats = 0.0, .numerator = 0}}}));
    CHECK_FALSE(isValid(Meter{.changes = {{.startBeats = 0.0, .denominator = -4}}}));
    CHECK_FALSE(isValid(Meter{.changes = {{.startBeats = std::numeric_limits<double>::infinity()}}}));
}

TEST_CASE("a meter is invalid with an oversized or odd time signature", "[meter]")
{
    for (constexpr std::int32_t kOddNoteValue = 6;
         const auto& [numerator, denominator] :
         {std::pair{kMaxNumerator + 1, kQuarterNoteValue}, std::pair{kQuarterNoteValue, kMaxDenominator * 2},
          std::pair{kQuarterNoteValue, kOddNoteValue}})
    {
        CHECK_FALSE(
            isValid(Meter{.changes = {{.startBeats = 0.0, .numerator = numerator, .denominator = denominator}}}));
    }
    CHECK(isValid(Meter{.changes = {{.startBeats = 0.0, .numerator = kMaxNumerator, .denominator = kMaxDenominator}}}));
}

TEST_CASE("time signatures starting a rounding error apart are equal", "[meter]")
{
    constexpr double kTenth = 0.1;
    constexpr double kFifth = 0.2;
    constexpr double kSum = 0.3;
    CHECK(TimeSignature{.startBeats = kTenth + kFifth} == TimeSignature{.startBeats = kSum});
    CHECK(BarPosition{.beatInBar = kTenth + kFifth} == BarPosition{.beatInBar = kSum});
    CHECK_FALSE(TimeSignature{.startBeats = kSum, .numerator = 3} == TimeSignature{.startBeats = kSum});
}
