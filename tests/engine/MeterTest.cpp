// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/Meter.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::analysis;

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

TEST_CASE("a time signature change in mid-bar starts a new bar", "[meter]")
{
    const Meter meter{.changes = {{.startBeats = 6.0, .numerator = 3, .denominator = 4}}};

    CHECK(barPosition(meter, 5.0) == BarPosition{.bar = 2, .beatInBar = 2.0});
    CHECK(barPosition(meter, 6.0) == BarPosition{.bar = 3, .beatInBar = 1.0});
}

TEST_CASE("the time signature at a beat is the last change before it", "[meter]")
{
    const TimeSignature threeFour{.startBeats = 8.0, .numerator = 3, .denominator = 4};
    const Meter meter{.changes = {threeFour}};

    CHECK(signatureAt(meter, 7.0) == TimeSignature{});
    CHECK(signatureAt(meter, 8.0) == threeFour);
    CHECK(signatureAt(meter, 20.0) == threeFour);
}

TEST_CASE("a bar lasts its beats counted in quarter notes", "[meter]")
{
    CHECK(barLengthBeats(TimeSignature{}) == 4.0);
    CHECK(barLengthBeats({.startBeats = 0.0, .numerator = 6, .denominator = 8}) == 3.0);
    CHECK(barLengthBeats({.startBeats = 0.0, .numerator = 7, .denominator = 8}) == 3.5);
    CHECK(barLengthBeats({.startBeats = 0.0, .numerator = 2, .denominator = 2}) == 4.0);
}
