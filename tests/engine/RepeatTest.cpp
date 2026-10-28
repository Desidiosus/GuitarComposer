// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Repeat.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

TEST_CASE("wrapped chords become the body of a repeat", "[repeat]")
{
    Section section = fourChords();

    wrapInRepeat(section, 1, 2, 4);

    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = 4});
}

TEST_CASE("a section holds only one repeat", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2, .passCount = 4});
    Section section = original;

    wrapInRepeat(section, 0, 1, 2);

    CHECK(section == original);
}

TEST_CASE("an empty run or a pass count out of range is not wrapped", "[repeat]")
{
    Section section = fourChords();

    wrapInRepeat(section, 1, 0, 4);
    wrapInRepeat(section, 2, 3, 4);
    wrapInRepeat(section, 0, 1, kMinPassCount - 1);
    wrapInRepeat(section, 0, 1, kMaxPassCount + 1);

    CHECK_FALSE(section.repeat.has_value());
}
