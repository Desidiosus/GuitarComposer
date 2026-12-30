// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include "ChordRowLayoutHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/Repeat.h"
#include "progression/SectionEditHelpers.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr std::array<std::size_t, 1> kFirstChord{0};
constexpr double kHalfBar = kCommonTimeBarBeats / 2;
constexpr bool kMoving = false;
constexpr bool kCopying = true;

} // namespace

TEST_CASE("a dropped chord goes in at the drop index", "[chord-placement]")
{
    CHECK(editedSection(fourChords(), chordDropEdit({chordNamed("Am")}, {.index = 1})).slots ==
          oneBarChords({"Em", "Am", "C", "G", "D"}).slots);
}

TEST_CASE("a chord dropped before the end sign goes inside the repeat", "[chord-placement]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    constexpr RowDrop kBeforeEndSign{.index = 3, .segmentSource = SegmentSource::PreviousSlot};

    CHECK(editedSection(section, chordDropEdit({chordNamed("Am")}, kBeforeEndSign)).repeat ==
          Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("a chord dropped on a chord replaces it and keeps its length", "[chord-placement]")
{
    const Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kTwoBars)}};

    CHECK(editedSection(section, chordDropEdit({chordNamed("Am")}, {.kind = DropKind::Replace, .index = 1})).slots ==
          std::vector{slot("C", kCommonTimeBarBeats), slot("Am", kTwoBars)});
}

TEST_CASE("several chords dropped on a chord go before it and replace nothing", "[chord-placement]")
{
    const auto edit = chordDropEdit({chordNamed("Am"), chordNamed("F")}, {.kind = DropKind::Replace, .index = 1});

    CHECK(editedSection(fourChords(), edit).slots == oneBarChords({"Em", "Am", "F", "C", "G", "D"}).slots);
}

TEST_CASE("a dragged chord moves to the drop index", "[chord-placement]")
{
    CHECK(editedSection(fourChords(), slotDropEdit(kFirstChord, {.index = 3}, kMoving)).slots ==
          oneBarChords({"C", "G", "Em", "D"}).slots);
}

TEST_CASE("a dragged chord goes on the drop's side of a repeat sign", "[chord-placement]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    constexpr RowDrop kBeforeEndSign{.index = 3, .segmentSource = SegmentSource::PreviousSlot};

    CHECK(editedSection(section, slotDropEdit(kFirstChord, kBeforeEndSign, kMoving)).repeat ==
          Repeat{.startSlot = 0, .bodySlotCount = 3});
    CHECK(editedSection(section, slotDropEdit(kFirstChord, kBeforeEndSign, kCopying)).repeat ==
          Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("a copied chord goes in at the drop index", "[chord-placement]")
{
    CHECK(editedSection(fourChords(), slotDropEdit(kFirstChord, {.index = 3}, kCopying)).slots ==
          oneBarChords({"Em", "C", "G", "Em", "D"}).slots);
}

TEST_CASE("a chord dropped on another replaces it", "[chord-placement]")
{
    constexpr RowDrop kOntoThird{.kind = DropKind::Replace, .index = 2};

    CHECK(editedSection(fourChords(), slotDropEdit(kFirstChord, kOntoThird, kMoving)).slots ==
          oneBarChords({"C", "Em", "D"}).slots);
    CHECK(editedSection(fourChords(), slotDropEdit(kFirstChord, kOntoThird, kCopying)).slots ==
          oneBarChords({"Em", "C", "Em", "D"}).slots);
}

TEST_CASE("several dragged chords dropped on another replace nothing", "[chord-placement]")
{
    const std::vector<std::size_t> dragged{0, 1};
    constexpr RowDrop kOntoLast{.kind = DropKind::Replace, .index = 3};

    CHECK(editedSection(fourChords(), slotDropEdit(dragged, kOntoLast, kMoving)).slots ==
          oneBarChords({"G", "Em", "C", "D"}).slots);
}

TEST_CASE("a drag past bar 64 can shorten a chord and give its length back", "[chord-placement]")
{
    const auto dragStart = oneBarChords(kBarsInFullSection);
    auto section = dragStart;
    const auto dragTo = [&](const double endBeats)
    {
        resizeFromDragStart(section, dragStart,
                            [&](Section& resized) { resizeSlots(resized, kFirstChord, 0, endBeats, 1.0, kTwoFour); });
    };

    dragTo(kHalfBar);
    CHECK(section.slots.front() == slot("Em", kHalfBar));
    dragTo(kCommonTimeBarBeats);
    CHECK(section == dragStart);
}

TEST_CASE("a drag changes the lengths and leaves the section's chords alone", "[chord-placement]")
{
    const auto dragStart = fourChords();
    auto section = dragStart;
    section.slots.front() = slot("Bm", section.slots.front().lengthBeats);

    resizeFromDragStart(section, dragStart,
                        [](Section& resized) { resizeSlots(resized, kFirstChord, 0, kHalfBar, 1.0, kCommonTime); });

    CHECK(section.slots.front() == slot("Bm", kHalfBar));
}

TEST_CASE("a dropped repeat sign moves its side of the repeat", "[chord-placement]")
{
    const Section original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    Section startMoved = original;
    Section endMoved = original;

    moveSign(startMoved, {.kind = SignKind::RepeatStart, .index = 0});
    moveSign(endMoved, {.kind = SignKind::RepeatEnd, .index = 4});

    CHECK(startMoved.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
    CHECK(endMoved.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
    CHECK(endMoved.slots == original.slots);
}

TEST_CASE("a held repeat sign snaps to the nearest bar line", "[chord-placement]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const auto& start = layout.repeatSigns->start;

    CHECK(nearestSignPosition(layout, section, kCommonTime, start, kNearEdge) ==
          SignPosition{.kind = SignKind::RepeatStart, .index = 0});
    CHECK(nearestSignPosition(layout, section, kCommonTime, start, xAt(layout, 2.2 * kCommonTimeBarBeats)) ==
          SignPosition{.kind = SignKind::RepeatStart, .index = 2});
}

TEST_CASE("a sign off the bar lines can stay where it is", "[chord-placement]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout =
        layoutChordRow(section, kThreeFour, kEighth, {.beatWidth = kBeatWidth, .signWidth = kSignWidth}, kVisible);
    const auto& start = layout.repeatSigns->start;

    CHECK(nearestSignPosition(layout, section, kThreeFour, start, start.area.left + kSignWidth / 2) ==
          positionOf(start));
}

TEST_CASE("a held start sign stops a bar before the end sign", "[chord-placement]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(nearestSignPosition(layout, section, kCommonTime, layout.repeatSigns->start, layout.sectionEnd) ==
          SignPosition{.kind = SignKind::RepeatStart, .index = 2});
}

TEST_CASE("a held sign skips a bar line a chord crosses", "[chord-placement]")
{
    const Section section = withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2 * kCommonTimeBarBeats),
                                                  slot("G", kCommonTimeBarBeats)}},
                                       {.startSlot = 0, .bodySlotCount = 1});
    const auto layout = layoutOf(section);
    const auto& end = layout.repeatSigns->end;

    CHECK(nearestSignPosition(layout, section, kCommonTime, end, xAt(layout, 1.8 * kCommonTimeBarBeats)) ==
          SignPosition{.kind = SignKind::RepeatEnd, .index = 1});
    CHECK(nearestSignPosition(layout, section, kCommonTime, end, xAt(layout, 2.2 * kCommonTimeBarBeats)) ==
          SignPosition{.kind = SignKind::RepeatEnd, .index = 2});
}
