// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

#include "SketchTestData.h"
#include "engine/sketch/Repeat.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr double kTwoBars = 2 * kCommonTimeBar;
constexpr std::array<std::size_t, 1> kFirstChord{0};
constexpr std::array<std::size_t, 1> kSecondChord{1};
constexpr double kHalfBar = kCommonTimeBar / 2;
constexpr bool kMoving = false;

Section repeatedHalfBars()
{
    return withRepeat({.slots = {slot("Em", kCommonTimeBar), slot("C", kHalfBar), slot("G", kHalfBar),
                                 slot("D", kCommonTimeBar), slot("Am", kCommonTimeBar)}},
                      {.startSlot = 1, .bodySlotCount = 2});
}

Section committed(const Section& dropped, const Section& dragStart)
{
    auto section = dropped;
    keepMovedSignsOnBarLines(section, dragStart, kCommonTime);
    return section;
}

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

TEST_CASE("a move onto a later rest lands one slot earlier", "[chord-placement]")
{
    auto section = fourChords();
    section.slots[2] = noChord(kCommonTimeBar);

    CHECK(moveToDrop(section, 0, {.kind = DropKind::Replace, .index = 2}) == 1);
    CHECK(section.slots ==
          std::vector{slot("C", kCommonTimeBar), slot("Em", kCommonTimeBar), slot("D", kCommonTimeBar)});
}

TEST_CASE("a move to an edge lands at that slot", "[chord-placement]")
{
    auto section = fourChords();

    CHECK(moveToDrop(section, 0, {.kind = DropKind::Insert, .index = 2}) == 2);
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), slot("G", kCommonTimeBar), slot("Em", kCommonTimeBar),
                                       slot("D", kCommonTimeBar)});
}

TEST_CASE("a copy onto a chord lands in its slot", "[chord-placement]")
{
    auto section = fourChords();

    CHECK(copyToDrop(section, 0, {.kind = DropKind::Replace, .index = 2}) == 2);
    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar),
                                       slot("Em", kCommonTimeBar), slot("D", kCommonTimeBar)});
}

TEST_CASE("a full section refuses a copy at an edge but not onto a chord", "[chord-placement]")
{
    auto section = fullSection();
    section.slots[0] = slot("Em", kCommonTimeBar);
    const auto original = section;

    CHECK_FALSE(copyToDrop(section, 0, {.kind = DropKind::Insert, .index = 1}).has_value());
    CHECK(section == original);
    CHECK(copyToDrop(section, 0, {.kind = DropKind::Replace, .index = 1}) == 1);
    CHECK(section.slots[1].chord == sketchChord("Em"));
}

TEST_CASE("a full section refuses to insert a chord that would leave a rest", "[chord-placement]")
{
    const auto original =
        withRepeat(fullSection(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1})}});
    auto section = original;

    CHECK_FALSE(moveToDrop(section, 1, {.kind = DropKind::Insert, .index = 3}).has_value());
    CHECK(section == original);
}

TEST_CASE("an Alt-copy between chords of a full section is blocked", "[chord-placement]")
{
    const auto section = fullSection();

    CHECK(isDropBlocked(section, kFirstChord, {.kind = DropKind::Insert, .index = 3}, true));
    CHECK_FALSE(isDropBlocked(section, kFirstChord, {.kind = DropKind::Replace, .index = 3}, true));
}

TEST_CASE("an Alt-copy into a section with room is not blocked", "[chord-placement]")
{
    CHECK_FALSE(isDropBlocked(fourChords(), kFirstChord, {.kind = DropKind::Insert, .index = 3}, true));
}

TEST_CASE("a move in a full section is blocked only when it leaves a rest", "[chord-placement]")
{
    const auto leavesRest =
        withRepeat(fullSection(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1})}});

    CHECK_FALSE(isDropBlocked(fullSection(), kFirstChord, {.kind = DropKind::Insert, .index = 3}, false));
    CHECK(isDropBlocked(leavesRest, kSecondChord, {.kind = DropKind::Insert, .index = 3}, false));
}

TEST_CASE("a drag that pushes a sign into a bar lands after the added rest", "[chord-placement]")
{
    const auto dragStart = repeatedHalfBars();
    auto section = dragStart;

    const auto placed =
        placeDragged(section, kSecondChord, {.kind = DropKind::Insert, .index = 4}, kMoving, kCommonTime);

    REQUIRE(placed.has_value());
    CHECK(placed->first == 5);
    CHECK(placed->rests == std::vector<std::size_t>{2});
    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("G", kHalfBar), noChord(kHalfBar),
                                       slot("D", kCommonTimeBar), slot("Am", kCommonTimeBar), slot("C", kHalfBar)});
    CHECK(section == committed(section, dragStart));
}

TEST_CASE("several dragged chords land after the rest the drop adds", "[chord-placement]")
{
    const auto dragStart = repeatedHalfBars();
    auto section = dragStart;

    const auto placed = placeDragged(section, std::vector<std::size_t>{1, 4}, {.kind = DropKind::Insert, .index = 5},
                                     kMoving, kCommonTime);

    REQUIRE(placed.has_value());
    CHECK(placed->first == 4);
    CHECK(placed->rests == std::vector<std::size_t>{2});
    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("G", kHalfBar), noChord(kHalfBar),
                                       slot("D", kCommonTimeBar), slot("C", kHalfBar), slot("Am", kCommonTimeBar)});
    CHECK(section == committed(section, dragStart));
}

TEST_CASE("a drag leaves a sign that was already inside a bar alone", "[chord-placement]")
{
    auto dragStart = repeatedHalfBars();
    dragStart.slots[1].lengthBeats = kCommonTimeBar;
    auto section = dragStart;

    const auto placed = placeDragged(section, std::array<std::size_t, 1>{4}, {.kind = DropKind::Insert, .index = 0},
                                     kMoving, kCommonTime);

    REQUIRE(placed.has_value());
    CHECK(placed->first == 0);
    CHECK(placed->rests.empty());
    CHECK(section.slots.size() == dragStart.slots.size());
    CHECK(section.repeat == Repeat{.startSlot = 2, .bodySlotCount = 2});
    CHECK(section == committed(section, dragStart));
}
