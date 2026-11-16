// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;
using namespace guitarcomposer::sketch;
using namespace testdata;

TEST_CASE("a full section takes no dropped chord", "[chord-placement]")
{
    auto section = fullSection();

    CHECK_FALSE(placeDroppedChord(section, {.kind = DropKind::Insert, .index = 1}, sketchChord("Am"), kCommonTime));
    CHECK(section == fullSection());
}

TEST_CASE("a dropped chord goes in at the drop's edge", "[chord-placement]")
{
    auto section = fourChords();

    CHECK(placeDroppedChord(section, {.kind = DropKind::Insert, .index = 0}, sketchChord("Am"), kCommonTime));
    CHECK(section.slots.size() == 5);
    CHECK(section.slots.front() == ChordSlot{.chord = sketchChord("Am"), .lengthBeats = kCommonTimeBar});
}

TEST_CASE("a chord dropped on a rest fills it and keeps its length", "[chord-placement]")
{
    constexpr double kTwoBars = 2 * kCommonTimeBar;
    Section section;
    section.slots = {slot("C", kCommonTimeBar), noChord(kTwoBars), slot("G", kCommonTimeBar)};

    CHECK(placeDroppedChord(section, {.kind = DropKind::Fill, .index = 1}, sketchChord("Am"), kCommonTime));
    CHECK(section.slots.size() == 3);
    CHECK(section.slots[1] == ChordSlot{.chord = sketchChord("Am"), .lengthBeats = kTwoBars});
}
