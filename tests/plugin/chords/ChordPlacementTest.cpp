// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include "ChordRowLayoutHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/Repeat.h"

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
constexpr std::array<std::size_t, 1> kSecondChord{1};
constexpr double kHalfBar = kCommonTimeBarBeats / 2;
constexpr bool kMoving = false;
constexpr bool kCopying = true;

Section repeatedHalfBars()
{
    return withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar),
                                 slot("D", kCommonTimeBarBeats), slot("Am", kCommonTimeBarBeats)}},
                      {.startSlot = 1, .bodySlotCount = 2});
}

bool dropAm(Section& section, const RowDrop drop)
{
    return dropChords(section, drop, std::array{chordNamed("Am")}, kCommonTime).has_value();
}

} // namespace

TEST_CASE("a full section rejects a dropped chord", "[chord-placement]")
{
    auto section = fullSection();

    CHECK_FALSE(dropAm(section, {.kind = DropKind::Insert, .index = 1}));
    CHECK(section == fullSection());
}

TEST_CASE("a dropped chord goes in at the drop index", "[chord-placement]")
{
    auto section = fourChords();

    CHECK(dropAm(section, {.kind = DropKind::Insert, .index = 0}));
    CHECK(section.slots.size() == 5);
    CHECK(section.slots.front() == ChordSlot{.chord = chordNamed("Am"), .lengthBeats = kCommonTimeBarBeats});
}

TEST_CASE("a chord dropped on a rest fills it and keeps its length", "[chord-placement]")
{
    Section section;
    section.slots = {slot("C", kCommonTimeBarBeats), noChord(kTwoBars), slot("G", kCommonTimeBarBeats)};

    CHECK(dropAm(section, {.kind = DropKind::Replace, .index = 1}));
    CHECK(section.slots.size() == 3);
    CHECK(section.slots[1] == ChordSlot{.chord = chordNamed("Am"), .lengthBeats = kTwoBars});
}

TEST_CASE("a chord dropped on a chord replaces it and keeps its length", "[chord-placement]")
{
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kTwoBars)}};

    CHECK(dropAm(section, {.kind = DropKind::Replace, .index = 1}));
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("Am", kTwoBars)});
}

TEST_CASE("a full section accepts a chord that replaces another", "[chord-placement]")
{
    auto section = fullSection();

    CHECK(dropAm(section, {.kind = DropKind::Replace, .index = 1}));
    CHECK(section.slots.size() == kQuarterNotesInFullSection);
    CHECK(section.slots[1].chord == chordNamed("Am"));
}

TEST_CASE("a replacing drop past the last chord is refused", "[chord-placement]")
{
    auto section = fourChords();

    CHECK_FALSE(dropAm(section, {.kind = DropKind::Replace, .index = section.slots.size()}));
    CHECK(section == fourChords());
}

TEST_CASE("several dropped chords go in one bar each in the order given", "[chord-placement]")
{
    Section section{.slots = {slot("C", kTwoBars), slot("G", kCommonTimeBarBeats)}};
    const std::array chords{chordNamed("Am"), chordNamed("F"), chordNamed("Em")};

    const auto result = dropChords(section, {.kind = DropKind::Insert, .index = 1}, chords, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(result->first == 1);
    CHECK(result->count == 3);
    CHECK(section.slots == std::vector{slot("C", kTwoBars), slot("Am", kCommonTimeBarBeats),
                                       slot("F", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("several chords dropped on a chord go before it and replace nothing", "[chord-placement]")
{
    auto section = fourChords();
    const std::array chords{chordNamed("Am"), chordNamed("F")};

    const auto result = dropChords(section, {.kind = DropKind::Replace, .index = 1}, chords, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(section.slots.size() == 6);
    CHECK(section.slots[1].chord == chordNamed("Am"));
    CHECK(section.slots[2].chord == chordNamed("F"));
    CHECK(section.slots[3] == fourChords().slots[1]);
}

TEST_CASE("dropped chords that don't fit are left out from the end", "[chord-placement]")
{
    auto section = fullSection();
    section.slots.resize(kQuarterNotesInFullSection - static_cast<std::size_t>(kCommonTimeBarBeats));
    const std::array chords{chordNamed("Am"), chordNamed("F")};

    const auto result = dropChords(section, {.kind = DropKind::Insert, .index = 0}, chords, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(result->count == 1);
    CHECK(section.slots.front().chord == chordNamed("Am"));
}

TEST_CASE("a dropped chord with too many notes is refused", "[chord-placement]")
{
    auto section = fourChords();
    const Chord tooManyNotes{.midiNotes = {36, 40, 43, 48, 52, 55, 60, 64, 67}};
    REQUIRE(tooManyNotes.midiNotes.size() == kMaxChordNotes + 1);

    CHECK_FALSE(dropChords(section, {.kind = DropKind::Replace, .index = 1}, std::array{tooManyNotes}, kCommonTime));
    CHECK_FALSE(dropChords(section, {.kind = DropKind::Insert, .index = 1}, std::array{tooManyNotes}, kCommonTime));
    CHECK_FALSE(dropChords(section, {.kind = DropKind::Insert, .index = 1},
                           std::array{chordNamed("Am"), tooManyNotes, chordNamed("F")}, kCommonTime));
    CHECK(section == fourChords());
}

TEST_CASE("a move onto a later rest lands one slot earlier", "[chord-placement]")
{
    auto section = fourChords();
    section.slots[2] = noChord(kCommonTimeBarBeats);

    CHECK(moveToDrop(section, 0, {.kind = DropKind::Replace, .index = 2}, kCommonTime) == 1);
    CHECK(section.slots ==
          std::vector{slot("C", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a move to an edge lands at that slot", "[chord-placement]")
{
    auto section = fourChords();

    CHECK(moveToDrop(section, 0, {.kind = DropKind::Insert, .index = 2}, kCommonTime) == 2);
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a copy onto a chord lands in its slot", "[chord-placement]")
{
    auto section = fourChords();

    CHECK(moveOrCopyDragged(section, kFirstChord, {.kind = DropKind::Replace, .index = 2}, kCopying, kCommonTime) == 2);
    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a full section refuses a copy at an edge but not onto a chord", "[chord-placement]")
{
    auto section = fullSection();
    section.slots[0] = slot("Em", kCommonTimeBarBeats);
    const auto original = section;

    CHECK_FALSE(moveOrCopyDragged(section, kFirstChord, {.kind = DropKind::Insert, .index = 1}, kCopying, kCommonTime)
                    .has_value());
    CHECK(section == original);
    CHECK(moveOrCopyDragged(section, kFirstChord, {.kind = DropKind::Replace, .index = 1}, kCopying, kCommonTime) == 1);
    CHECK(section.slots[1].chord == chordNamed("Em"));
}

TEST_CASE("a full section refuses to insert a chord that would leave a rest", "[chord-placement]")
{
    const auto original =
        withRepeat(fullSection(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1});
    auto section = original;

    CHECK_FALSE(moveToDrop(section, 1, {.kind = DropKind::Insert, .index = 3}, kCommonTime).has_value());
    CHECK(section == original);
}

TEST_CASE("an Alt-copy between chords of a full section is rejected", "[chord-placement]")
{
    const auto section = fullSection();

    CHECK(isDropRejected(section, kFirstChord, {.kind = DropKind::Insert, .index = 3}, true, kCommonTime));
    CHECK_FALSE(isDropRejected(section, kFirstChord, {.kind = DropKind::Replace, .index = 3}, true, kCommonTime));
}

TEST_CASE("an Alt-copy into a section with bars left is not rejected", "[chord-placement]")
{
    CHECK_FALSE(isDropRejected(fourChords(), kFirstChord, {.kind = DropKind::Insert, .index = 3}, true, kCommonTime));
}

TEST_CASE("a move in a full section is rejected only when it leaves a rest", "[chord-placement]")
{
    const auto leavesRest =
        withRepeat(fullSection(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1});

    CHECK_FALSE(isDropRejected(fullSection(), kFirstChord, {.kind = DropKind::Insert, .index = 3}, false, kCommonTime));
    CHECK(isDropRejected(leavesRest, kSecondChord, {.kind = DropKind::Insert, .index = 3}, false, kCommonTime));
}

TEST_CASE("a chord moves across a sign in a full section", "[chord-placement]")
{
    auto section = withRepeat(fullSection(), {.startSlot = 4, .bodySlotCount = 4});
    constexpr RowDrop kAfterRepeat{.kind = DropKind::Insert, .index = 10};

    CHECK_FALSE(isDropRejected(section, kFirstChord, kAfterRepeat, kMoving, kCommonTime));
    CHECK(moveOrCopyDragged(section, kFirstChord, kAfterRepeat, kMoving, kCommonTime).has_value());
    CHECK(section.slots.size() == fullSection().slots.size());
    CHECK(section.repeat == Repeat{.startSlot = 3, .bodySlotCount = 4});
}

TEST_CASE("several chords dropped back in their own place are not rejected", "[chord-placement]")
{
    CHECK_FALSE(isDropRejected(fullSection(), std::vector<std::size_t>{1, 2}, {.kind = DropKind::Insert, .index = 2},
                               kMoving, kCommonTime));
}

TEST_CASE("an ending's chords held in place in a full section are not rejected", "[chord-placement]")
{
    const auto section = withRepeat(oneBarChords(kBarsInFullSection), {.firstEndingSlotCount = 2});

    CHECK_FALSE(isDropRejected(section, std::vector<std::size_t>{1, 2}, {.kind = DropKind::Insert, .index = 2}, kMoving,
                               kCommonTime));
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

TEST_CASE("a chord moved out of a repeat without endings leaves no rest", "[chord-placement]")
{
    auto section = repeatedHalfBars();

    CHECK(moveOrCopyDragged(section, kSecondChord, {.kind = DropKind::Insert, .index = 4}, kMoving, kCommonTime) == 4);
    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kHalfBar),
                                       slot("D", kCommonTimeBarBeats), slot("Am", kCommonTimeBarBeats),
                                       slot("C", kHalfBar)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("the last chord in a repeat moves out after it", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto result = moveOrCopyDragged(
        section, std::array<std::size_t, 1>{2},
        {.kind = DropKind::Insert, .index = 2, .segmentSource = SegmentSource::NextSlot}, kMoving, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(*result == 2);
    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a chord moves before a repeat that starts the section", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});

    const auto result = moveOrCopyDragged(
        section, std::array<std::size_t, 1>{3},
        {.kind = DropKind::Insert, .index = 0, .segmentSource = SegmentSource::PreviousSlot}, kMoving, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(*result == 0);
    CHECK(section.slots.front() == fourChords().slots.back());
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
}

TEST_CASE("several chords at a repeat's start move out before it", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 3});

    const auto result = moveOrCopyDragged(
        section, std::vector<std::size_t>{1, 2},
        {.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot}, kMoving, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 3, .bodySlotCount = 1});
}

TEST_CASE("a chord dropped before the end sign goes inside the repeat", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    CHECK(dropAm(section, {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot}));
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("several chords dropped before the end sign go inside the repeat", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const std::array chords{chordNamed("Am"), chordNamed("F")};

    const auto result =
        dropChords(section, {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot},
                   chords, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(section.slots[3].chord == chordNamed("Am"));
    CHECK(section.slots[4].chord == chordNamed("F"));
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 4});
}

TEST_CASE("chords across a repeat's start move to either side of its sign", "[chord-placement]")
{
    const auto dragStart = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const std::vector<std::size_t> dragged{0, 1};
    auto inside = dragStart;
    auto before = dragStart;

    const auto movedInside = moveOrCopyDragged(
        inside, dragged, {.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::NextSlot}, kMoving,
        kCommonTime);
    const auto movedBefore = moveOrCopyDragged(
        before, dragged, {.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot}, kMoving,
        kCommonTime);

    REQUIRE(movedInside.has_value());
    REQUIRE(movedBefore.has_value());
    CHECK(inside.slots == fourChords().slots);
    CHECK(inside.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
    CHECK(before.slots == fourChords().slots);
    CHECK(before.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
}

TEST_CASE("chords across a repeat's start dropped at bar 1 stay before it", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto result = moveOrCopyDragged(
        section, std::vector<std::size_t>{0, 1},
        {.kind = DropKind::Insert, .index = 0, .segmentSource = SegmentSource::NextSlot}, kMoving, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(*result == 0);
    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
}

TEST_CASE("chords across a repeat's end move to either side of its sign", "[chord-placement]")
{
    const auto dragStart = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const std::vector<std::size_t> dragged{2, 3};
    auto inside = dragStart;
    auto after = dragStart;

    const auto movedInside = moveOrCopyDragged(
        inside, dragged, {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot}, kMoving,
        kCommonTime);
    const auto movedAfter = moveOrCopyDragged(
        after, dragged, {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::NextSlot}, kMoving,
        kCommonTime);

    REQUIRE(movedInside.has_value());
    REQUIRE(movedAfter.has_value());
    CHECK(inside.slots == fourChords().slots);
    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
    CHECK(after.slots == fourChords().slots);
    CHECK(after.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a chord copied before the end sign goes inside the repeat", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto result = moveOrCopyDragged(
        section, std::array<std::size_t, 1>{3},
        {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot}, kCopying, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(section.slots[3] == fourChords().slots[3]);
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("chords copied before the end sign go inside the repeat", "[chord-placement]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto result = moveOrCopyDragged(
        section, std::vector<std::size_t>{0, 3},
        {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot}, kCopying, kCommonTime);

    REQUIRE(result.has_value());
    CHECK(section.slots[3] == fourChords().slots[0]);
    CHECK(section.slots[4] == fourChords().slots[3]);
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 4});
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
