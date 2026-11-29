// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr double kTwoBars = 2 * kCommonTimeBar;

} // namespace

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
    Section section;
    section.slots = {slot("C", kCommonTimeBar), noChord(kTwoBars), slot("G", kCommonTimeBar)};

    CHECK(placeDroppedChord(section, {.kind = DropKind::Replace, .index = 1}, sketchChord("Am"), kCommonTime));
    CHECK(section.slots.size() == 3);
    CHECK(section.slots[1] == ChordSlot{.chord = sketchChord("Am"), .lengthBeats = kTwoBars});
}

TEST_CASE("a chord dropped on a chord replaces it and keeps its length", "[chord-placement]")
{
    Section section{.slots = {slot("C", kCommonTimeBar), slot("G", kTwoBars)}};

    CHECK(placeDroppedChord(section, {.kind = DropKind::Replace, .index = 1}, sketchChord("Am"), kCommonTime));
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), slot("Am", kTwoBars)});
}

TEST_CASE("a full section takes a chord that replaces another", "[chord-placement]")
{
    auto section = fullSection();

    CHECK(placeDroppedChord(section, {.kind = DropKind::Replace, .index = 1}, sketchChord("Am"), kCommonTime));
    CHECK(section.slots.size() == kMaxSlotsPerSection);
    CHECK(section.slots[1].chord == sketchChord("Am"));
}

TEST_CASE("a replacing drop past the last chord is refused", "[chord-placement]")
{
    auto section = fourChords();

    CHECK_FALSE(placeDroppedChord(section, {.kind = DropKind::Replace, .index = section.slots.size()},
                                  sketchChord("Am"), kCommonTime));
    CHECK(section == fourChords());
}
