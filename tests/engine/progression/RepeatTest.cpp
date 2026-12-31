// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Repeat.h"

#include "SectionEditHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/SectionEdit.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kHalfBar = kCommonTimeBarBeats / 2;

Section halfBarsInSecondBar()
{
    return {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar),
                      slot("D", kCommonTimeBarBeats)}};
}

} // namespace

TEST_CASE("the bars from a chord to the end sign become the first ending", "[repeat]")
{
    const auto section =
        editedSection(withRepeat(fourChords(), {.bodySlotCount = 4, .passCount = 3}), AddEndings{.firstSelected = 2});

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.bodySlotCount = 2, .passCount = 3, .firstEndingSlotCount = 2});
}

TEST_CASE("a chord inside a bar starts the first ending at its bar line", "[repeat]")
{
    const auto section =
        editedSection(withRepeat(halfBarsInSecondBar(), {.bodySlotCount = 4}), AddEndings{.firstSelected = 2});

    CHECK(section.repeat == Repeat{.bodySlotCount = 1, .firstEndingSlotCount = 3});
}

TEST_CASE("the first ending leaves a bar of the repeat before it", "[repeat]")
{
    const Section fromSecondBar = withRepeat(halfBarsInSecondBar(), {.startSlot = 1, .bodySlotCount = 3});

    checkRejected(fromSecondBar, AddEndings{.firstSelected = 1});
    checkRejected(fromSecondBar, AddEndings{.firstSelected = 2});
    CHECK(editedSection(fromSecondBar, AddEndings{.firstSelected = 3}).repeat ==
          Repeat{.startSlot = 1, .bodySlotCount = 2, .firstEndingSlotCount = 1});
}

TEST_CASE("chords outside the repeat can't start the endings", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    checkRejected(section, AddEndings{.firstSelected = 0});
    checkRejected(section, AddEndings{.firstSelected = 3});
}

TEST_CASE("a repeat with endings gets no more", "[repeat]")
{
    checkRejected(withRepeat(fourChords(), {.bodySlotCount = 3, .firstEndingSlotCount = 1}),
                  AddEndings{.firstSelected = 1});
}

TEST_CASE("a section without a repeat gets no endings", "[repeat]")
{
    checkRejected(fourChords(), AddEndings{.firstSelected = 1});
}

TEST_CASE("removing the endings keeps the first ending's chords in the repeat", "[repeat]")
{
    const auto section = editedSection(
        withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 2}), RemoveEndings{});

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("dragging the start sign moves chords in or out of the body", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2, .passCount = 3});

    CHECK(editedSection(section, MoveRepeatStart{0}).repeat ==
          Repeat{.startSlot = 0, .bodySlotCount = 3, .passCount = 3});
    CHECK(editedSection(section, MoveRepeatStart{2}).repeat ==
          Repeat{.startSlot = 2, .bodySlotCount = 1, .passCount = 3});
}

TEST_CASE("dragging the end sign moves chords in or out of the body", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2, .passCount = 3});

    CHECK(editedSection(section, MoveRepeatEnd{4}).repeat ==
          Repeat{.startSlot = 1, .bodySlotCount = 3, .passCount = 3});
    CHECK(editedSection(section, MoveRepeatEnd{2}).repeat ==
          Repeat{.startSlot = 1, .bodySlotCount = 1, .passCount = 3});
}

TEST_CASE("a repeat sign moves only to bar lines", "[repeat]")
{
    const Section section = withRepeat(halfBarsInSecondBar(), {.startSlot = 0, .bodySlotCount = 1});

    checkRejected(section, MoveRepeatEnd{2});
    CHECK(editedSection(section, MoveRepeatEnd{3}).repeat == Repeat{.bodySlotCount = 3});
}

TEST_CASE("a repeat sign inside a bar can stay where it is", "[repeat]")
{
    const Section section = withRepeat(halfBarsInSecondBar(), {.startSlot = 0, .bodySlotCount = 2});

    checkUnchanged(section, MoveRepeatEnd{2});
    checkUnchanged(withRepeat(halfBarsInSecondBar(), {.startSlot = 2, .bodySlotCount = 2}), MoveRepeatStart{2});
}

TEST_CASE("a repeat sign stays a whole bar away from the other sign", "[repeat]")
{
    const Section startInsideBar = withRepeat(halfBarsInSecondBar(), {.startSlot = 2, .bodySlotCount = 2});
    const Section endInsideBar = withRepeat(halfBarsInSecondBar(), {.startSlot = 1, .bodySlotCount = 1});

    checkRejected(startInsideBar, MoveRepeatEnd{3});
    checkRejected(withRepeat(halfBarsInSecondBar(), {.startSlot = 0, .bodySlotCount = 2}), MoveRepeatStart{1});
    CHECK(editedSection(endInsideBar, MoveRepeatStart{0}).repeat == Repeat{.startSlot = 0, .bodySlotCount = 2});
}

TEST_CASE("the repeat signs can't pass each other", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    checkRejected(section, MoveRepeatStart{3});
    checkRejected(section, MoveRepeatEnd{1});
}

TEST_CASE("the end sign can't move past the end of the section", "[repeat]")
{
    checkRejected(withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2}), MoveRepeatEnd{5});
}

TEST_CASE("a section without a repeat has no signs to move", "[repeat]")
{
    checkRejected(fourChords(), MoveRepeatStart{0});
    checkRejected(fourChords(), MoveRepeatEnd{4});
}

TEST_CASE("the start sign stays a whole bar before the first ending", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});

    checkRejected(section, MoveRepeatStart{2});
    CHECK(editedSection(section, MoveRepeatStart{1}).repeat ==
          Repeat{.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
}

TEST_CASE("the end sign dragged right adds bars to the first ending", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});

    CHECK(editedSection(section, MoveRepeatEnd{4}).repeat == Repeat{.bodySlotCount = 2, .firstEndingSlotCount = 2});
}

TEST_CASE("the end sign dragged left inside the first ending shortens it", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.bodySlotCount = 1, .firstEndingSlotCount = 3});

    CHECK(editedSection(section, MoveRepeatEnd{2}).repeat == Repeat{.bodySlotCount = 1, .firstEndingSlotCount = 1});
}

TEST_CASE("the end sign dragged to the first ending's start removes the endings", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 3, .firstEndingSlotCount = 1});

    const auto ontoTheStart = editedSection(section, MoveRepeatEnd{2});
    CHECK(ontoTheStart.slots == fourChords().slots);
    CHECK(ontoTheStart.repeat == Repeat{.bodySlotCount = 2, .passCount = 3});
    CHECK(editedSection(section, MoveRepeatEnd{1}).repeat == Repeat{.bodySlotCount = 1, .passCount = 3});
}

TEST_CASE("the first ending's bar count counts bars and not chords", "[repeat]")
{
    const Section halfBarsInEnding = withRepeat(halfBarsInSecondBar(), {.bodySlotCount = 1, .firstEndingSlotCount = 3});

    CHECK(firstEndingBarCount(halfBarsInEnding, kCommonTime) == 2);
    CHECK(firstEndingBarCount(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}), kCommonTime) ==
          1);
}

TEST_CASE("a first ending that ends inside its first bar counts as one bar", "[repeat]")
{
    const Section endingOfHalfBar = withRepeat(halfBarsInSecondBar(), {.bodySlotCount = 1, .firstEndingSlotCount = 1});

    CHECK(firstEndingBarCount(endingOfHalfBar, kCommonTime) == 1);
}

TEST_CASE("a repeat is valid only when it stays inside its section", "[repeat]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = 2, .firstEndingSlotCount = 1};

    CHECK(isValidRepeat(repeat, 4));
    CHECK_FALSE(isValidRepeat(repeat, 3));
}

TEST_CASE("a repeat without a body or with too many passes is not valid", "[repeat]")
{
    const Repeat good{.startSlot = 0, .bodySlotCount = 1, .passCount = 3, .firstEndingSlotCount = 1};
    auto emptyBody = good;
    emptyBody.bodySlotCount = 0;
    auto tooManyPasses = good;
    tooManyPasses.passCount = kMaxPassCount + 1;

    CHECK(isValidRepeat(good, 8));
    CHECK_FALSE(isValidRepeat(emptyBody, 8));
    CHECK_FALSE(isValidRepeat(tooManyPasses, 8));
}

namespace
{

Section chordAcrossFirstBarLine()
{
    return {.slots = {slot("Em", kHalfBar), slot("C", kCommonTimeBarBeats), slot("G", kHalfBar),
                      slot("D", kCommonTimeBarBeats)}};
}

} // namespace

TEST_CASE("a range inside a bar widens to the bar lines around it", "[repeat]")
{
    CHECK(wholeBarsAround(halfBarsInSecondBar(), kCommonTime, {.first = 2, .count = 1}) ==
          SlotRange{.first = 1, .count = 2});
}

TEST_CASE("a chord across a bar line widens the range to the next free bar line", "[repeat]")
{
    CHECK(wholeBarsAround(chordAcrossFirstBarLine(), kCommonTime, {.first = 2, .count = 1}) ==
          SlotRange{.first = 0, .count = 3});
}

TEST_CASE("a range on bar lines stays as it is", "[repeat]")
{
    CHECK(wholeBarsAround(fourChords(), kCommonTime, {.first = 1, .count = 2}) == SlotRange{.first = 1, .count = 2});
}

TEST_CASE("repeated bars play twice", "[repeat]")
{
    const auto section = editedSection(halfBarsInSecondBar(), AddRepeat{.indices = {1}});

    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = kMinPassCount});
}

TEST_CASE("a repeat that ends inside the last bar gets no rest", "[repeat]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar)}};

    const auto section = editedSection(original, AddRepeat{.indices = {0, 1}});

    CHECK(section.slots == original.slots);
    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = kMinPassCount});
}

TEST_CASE("nothing selected repeats the whole section", "[repeat]")
{
    CHECK(editedSection(fourChords(), AddRepeat{}).repeat ==
          Repeat{.startSlot = 0, .bodySlotCount = 4, .passCount = kMinPassCount});
}

TEST_CASE("a section holds only one repeat", "[repeat]")
{
    checkRejected(withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2}), AddRepeat{.indices = {0}});
}

TEST_CASE("a section without chords gets no repeat", "[repeat]")
{
    checkRejected({}, AddRepeat{});
    checkRejected({.slots = {noChord(kCommonTimeBarBeats)}}, AddRepeat{});
}

TEST_CASE("a repeat from past the end of the section is rejected", "[repeat]")
{
    checkRejected(fourChords(), AddRepeat{.indices = {9}});
}

TEST_CASE("removing a repeat keeps its chords", "[repeat]")
{
    const auto repeated = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});

    CHECK(editedSection(repeated, RemoveRepeat{}) == fourChords());
}
