// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Repeat.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <vector>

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

TEST_CASE("zero slots or a pass count out of range is not wrapped", "[repeat]")
{
    Section section = fourChords();

    wrapInRepeat(section, 1, 0, 4);
    wrapInRepeat(section, 2, 3, 4);
    wrapInRepeat(section, 0, 1, kMinPassCount - 1);
    wrapInRepeat(section, 0, 1, kMaxPassCount + 1);

    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("the body's last chords can become an ending", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.bodySlotCount = 4, .passCount = 4});

    markEnding(section, 3, 1, {1, 2, 3});

    CHECK(section.repeat == Repeat{.bodySlotCount = 3, .passCount = 4, .endings = {ending(1, {1, 2, 3})}});
}

TEST_CASE("the chords after the repeat can become an ending", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 4, .endings = {ending(1, {1})}});

    markEnding(section, 3, 1, {4});

    CHECK(section.repeat == Repeat{.bodySlotCount = 2, .passCount = 4, .endings = {ending(1, {1}), ending(1, {4})}});
}

TEST_CASE("an ending sits right after the body or the last ending", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.bodySlotCount = 3, .passCount = 4});
    Section section = original;

    markEnding(section, 1, 1, {1});
    markEnding(section, 0, 3, {1});
    markEnding(section, 0, 4, {1});

    CHECK(section == original);
}

TEST_CASE("an ending's passes lie within the pass count", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.bodySlotCount = 3, .passCount = 4});
    Section section = original;

    markEnding(section, 2, 1, {});
    markEnding(section, 2, 1, {0, 1});
    markEnding(section, 2, 1, {4, 5});

    CHECK(section == original);
}

TEST_CASE("ticking a pass another ending holds moves it", "[repeat]")
{
    Section section =
        withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 3, .endings = {ending(1, {1, 2}), ending(1, {3})}});

    setEndingPasses(section, 1, {2, 3});

    CHECK(section.repeat->endings == std::vector{ending(1, {1}), ending(1, {2, 3})});
}

TEST_CASE("an ending that loses its only pass becomes plain chords", "[repeat]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                              slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                              slot("B7", kCommonTimeBarBeats)},
                    .repeat = Repeat{.passCount = 3, .endings = {ending(1, {1}), ending(1, {2}), ending(1, {3})}}};

    setEndingPasses(section, 2, {1, 3});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("D", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("B7", kCommonTimeBarBeats)});
    CHECK(section.repeat->endings == std::vector{ending(1, {2}), ending(1, {1, 3})});
}

TEST_CASE("a removed ending's chords follow the other endings", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});

    removeEnding(section, 0);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat->endings == std::vector{ending(1, {2})});
}

TEST_CASE("more passes move the final ending and fill the middle", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {1, 2, 3}), ending(1, {4})}});

    setPassCount(section, 6);

    CHECK(section.repeat == Repeat{.passCount = 6, .endings = {ending(1, {1, 2, 3, 4, 5}), ending(1, {6})}});
}

TEST_CASE("without a final ending added passes stay uncovered", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {1}), ending(1, {2})}});

    setPassCount(section, 6);

    CHECK(section.repeat == Repeat{.passCount = 6, .endings = {ending(1, {1}), ending(1, {2})}});
}

TEST_CASE("fewer passes keep only as many endings as passes", "[repeat]")
{
    const Section original = withRepeat(
        fourChords(), {.passCount = 4, .endings = {ending(1, {1}), ending(1, {2}), ending(1, {3}), ending(1, {4})}});
    Section section = original;

    setPassCount(section, 2);

    CHECK(section.slots == original.slots);
    CHECK(section.repeat == Repeat{.passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});
}

TEST_CASE("fewer passes move the final ending to the last pass", "[repeat]")
{
    const Section original =
        withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {1, 2, 3}), ending(1, {4})}});
    Section twoPasses = original;
    Section threePasses = original;

    setPassCount(twoPasses, 2);
    setPassCount(threePasses, 3);

    CHECK(twoPasses.repeat == Repeat{.passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});
    CHECK(threePasses.repeat == Repeat{.passCount = 3, .endings = {ending(1, {1, 2}), ending(1, {3})}});
}

TEST_CASE("a final ending over several passes keeps its lower ones", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {2, 3, 4})}});

    setPassCount(section, 3);

    CHECK(section.repeat == Repeat{.passCount = 3, .endings = {ending(1, {2, 3})}});
}

TEST_CASE("without a final ending fewer passes leave the last uncovered", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {1}), ending(1, {2})}});

    setPassCount(section, 3);

    CHECK(section.repeat == Repeat{.passCount = 3, .endings = {ending(1, {1}), ending(1, {2})}});
}

TEST_CASE("an ending left without passes takes the lowest free pass", "[repeat]")
{
    Section section =
        withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {3}), ending(1, {1}), ending(1, {4})}});

    setPassCount(section, 3);

    CHECK(section.repeat == Repeat{.passCount = 3, .endings = {ending(1, {2}), ending(1, {1}), ending(1, {3})}});
}

TEST_CASE("an ending with no free pass left becomes plain chords", "[repeat]")
{
    Section section =
        withRepeat(fourChords(), {.passCount = 4, .endings = {ending(1, {3}), ending(1, {1, 2}), ending(1, {4})}});

    setPassCount(section, 3);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("D", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.passCount = 3, .endings = {ending(1, {1, 2}), ending(1, {3})}});
}

TEST_CASE("the pass count stays between two and sixteen", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.passCount = 4});
    Section section = original;

    setPassCount(section, kMinPassCount - 1);
    setPassCount(section, kMaxPassCount + 1);

    CHECK(section == original);
}

TEST_CASE("dragging the start sign moves chords in or out of the body", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2, .passCount = 2});
    Section earlier = original;
    Section later = original;
    Section pastTheEnd = original;

    moveRepeatStart(earlier, 0);
    moveRepeatStart(later, 2);
    moveRepeatStart(pastTheEnd, 3);

    CHECK(earlier.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3, .passCount = 2});
    CHECK(later.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1, .passCount = 2});
    CHECK(pastTheEnd == original);
}

TEST_CASE("dragging the end sign moves chords in or out of the body", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2, .passCount = 2});
    Section later = original;
    Section ontoTheStart = original;

    moveRepeatEnd(later, 4);
    moveRepeatEnd(ontoTheStart, 1);

    CHECK(later.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3, .passCount = 2});
    CHECK(ontoTheStart == original);
}

TEST_CASE("a repeat sign moves only to bar lines", "[repeat]")
{
    const Section section = withRepeat(halfBarsInSecondBar(), {.startSlot = 0, .bodySlotCount = 1});

    CHECK(canMoveRepeatEnd(section, kCommonTime, 3));
    CHECK(canMoveRepeatEnd(section, kCommonTime, 4));
    CHECK_FALSE(canMoveRepeatEnd(section, kCommonTime, 2));
}

TEST_CASE("a repeat sign stays a whole bar away from the other sign", "[repeat]")
{
    const Section startInsideBar = withRepeat(halfBarsInSecondBar(), {.startSlot = 2, .bodySlotCount = 2});
    const Section endInsideBar = withRepeat(halfBarsInSecondBar(), {.startSlot = 0, .bodySlotCount = 2});

    CHECK_FALSE(canMoveRepeatEnd(startInsideBar, kCommonTime, 3));
    CHECK(canMoveRepeatEnd(startInsideBar, kCommonTime, 4));
    CHECK_FALSE(canMoveRepeatStart(endInsideBar, kCommonTime, 1));
    CHECK(canMoveRepeatStart(endInsideBar, kCommonTime, 0));
}

TEST_CASE("the start sign can't pass the end sign", "[repeat]")
{
    const Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    CHECK(canMoveRepeatStart(section, kCommonTime, 2));
    CHECK_FALSE(canMoveRepeatStart(section, kCommonTime, 3));
    CHECK_FALSE(canMoveRepeatEnd(section, kCommonTime, 1));
}

TEST_CASE("a section without a repeat has no signs to move", "[repeat]")
{
    CHECK_FALSE(canMoveRepeatStart(fourChords(), kCommonTime, 0));
    CHECK_FALSE(canMoveRepeatEnd(fourChords(), kCommonTime, 4));
}

TEST_CASE("dragging the end sign removes the endings", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 3, .endings = {ending(1, {1})}});

    moveRepeatEnd(section, 1);

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.bodySlotCount = 1, .passCount = 3});
}

TEST_CASE("the last ending's end grows into the chords after it", "[repeat]")
{
    const Section original =
        withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 2, .endings = {ending(1, {1})}});
    Section longer = original;
    Section empty = original;

    moveEndingEnd(longer, 0, 4);
    moveEndingEnd(empty, 0, 2);

    CHECK(longer.repeat->endings == std::vector{ending(2, {1})});
    CHECK(empty == original);
}

TEST_CASE("an ending's end trades chords with the next ending", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.passCount = 2, .endings = {ending(1, {1}), ending(2, {2})}});
    Section traded = original;
    Section swallowed = original;

    moveEndingEnd(traded, 0, 3);
    moveEndingEnd(swallowed, 0, 4);

    CHECK(traded.repeat->endings == std::vector{ending(2, {1}), ending(1, {2})});
    CHECK(swallowed == original);
}

TEST_CASE("a repeat is valid only when it stays inside its section", "[repeat]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = 2, .endings = {ending(1, {1})}};

    CHECK(isValidRepeat(repeat, 4));
    CHECK_FALSE(isValidRepeat(repeat, 3));
}

TEST_CASE("a repeat with broken passes or counts is not valid", "[repeat]")
{
    const Repeat good{.startSlot = 0, .bodySlotCount = 1, .passCount = 3, .endings = {ending(1, {1}), ending(1, {2})}};
    auto shared = good;
    shared.endings[1].passes = {1};
    auto outOfRange = good;
    outOfRange.endings[0].passes = {4};
    auto noPasses = good;
    noPasses.endings[0].passes = {};
    auto emptyEnding = good;
    emptyEnding.endings[0].slotCount = 0;
    auto emptyBody = good;
    emptyBody.bodySlotCount = 0;
    auto tooManyPasses = good;
    tooManyPasses.passCount = kMaxPassCount + 1;

    CHECK(isValidRepeat(good, 8));
    for (const auto& broken : {shared, outOfRange, noPasses, emptyEnding, emptyBody, tooManyPasses})
    {
        CHECK_FALSE(isValidRepeat(broken, 8));
    }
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
    Section section = halfBarsInSecondBar();

    toggleRepeat(section, kCommonTime, std::vector<std::size_t>{1});

    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = kMinPassCount});
}

TEST_CASE("a repeat that ends inside the last bar is filled with a rest", "[repeat]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar)}};

    toggleRepeat(section, kCommonTime, std::vector<std::size_t>{0, 1});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), noChord(kHalfBar)});
    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3, .passCount = kMinPassCount});
}

TEST_CASE("a rest before the start sign goes outside the repeat", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 2, .bodySlotCount = 2});
    const Section before = section;
    section.slots[1].lengthBeats = kHalfBar;

    alignMovedSignsToBarLines(section, before, kCommonTime);

    CHECK(section.slots[2] == noChord(kHalfBar));
    CHECK(section.repeat == Repeat{.startSlot = 3, .bodySlotCount = 2});
}

TEST_CASE("a rest before the end sign goes inside the repeat", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});
    const Section before = section;
    section.slots[1].lengthBeats = kHalfBar;

    alignMovedSignsToBarLines(section, before, kCommonTime);

    CHECK(section.slots[2] == noChord(kHalfBar));
    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
}

TEST_CASE("a rest before an ending's end goes inside the ending", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.bodySlotCount = 2, .endings = {ending(1, {1})}});
    const Section before = section;
    section.slots[2].lengthBeats = kHalfBar;

    alignMovedSignsToBarLines(section, before, kCommonTime);

    CHECK(section.slots[3] == noChord(kHalfBar));
    CHECK(section.repeat == Repeat{.bodySlotCount = 2, .endings = {ending(2, {1})}});
}

TEST_CASE("a full section takes no edit that needs a rest before a sign", "[repeat]")
{
    const Section before = withRepeat(fullSection(), {.bodySlotCount = 4});
    Section section = before;
    section.repeat->bodySlotCount = 3;
    const Section edited = section;

    CHECK_FALSE(alignMovedSignsToBarLines(section, before, kCommonTime).has_value());
    CHECK(section == edited);
}

TEST_CASE("a chord deleted in a section past bar 64 leaves a rest before the sign", "[repeat]")
{
    auto section = withRepeat(fullSection(), {.bodySlotCount = 4});
    section.slots.push_back(slot("C", kCommonTimeBarBeats));
    const Section before = section;
    deleteSlot(section, 0);

    CHECK(alignMovedSignsToBarLines(section, before, kCommonTime) == std::vector<std::size_t>{3});
    CHECK(section.slots[3] == noChord(1.0));
}

TEST_CASE("a section past bar 64 that ends inside a bar can't be repeated whole", "[repeat]")
{
    auto section = fullSection();
    section.slots.push_back(slot("C", kHalfBar));
    const Section before = section;

    CHECK_FALSE(toggleRepeat(section, kCommonTime, {}));
    CHECK(section == before);
}

TEST_CASE("an edit before a sign already inside a bar leaves it there", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 2, .bodySlotCount = 2});
    section.slots[1].lengthBeats = kHalfBar;
    const Section before = section;
    section.slots[0] = slot("Am", kCommonTimeBarBeats);
    const Section edited = section;

    alignMovedSignsToBarLines(section, before, kCommonTime);

    CHECK(section == edited);
}

TEST_CASE("an edit after a sign already inside a bar leaves it there", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});
    section.slots[1].lengthBeats = kHalfBar;
    const Section before = section;
    section.slots[3].lengthBeats = kHalfBar;
    const Section edited = section;

    alignMovedSignsToBarLines(section, before, kCommonTime);

    CHECK(section == edited);
}

TEST_CASE("an edit moving one sign into a bar fills only that sign's bar", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    section.slots[2].lengthBeats = kHalfBar;
    const Section before = section;
    section.slots[0].lengthBeats = kHalfBar;

    alignMovedSignsToBarLines(section, before, kCommonTime);

    CHECK(section.slots[1] == noChord(kHalfBar));
    CHECK(section.repeat == Repeat{.startSlot = 2, .bodySlotCount = 2});
    CHECK(section.slots.size() == fourChords().slots.size() + 1);
}

TEST_CASE("nothing selected repeats the whole section", "[repeat]")
{
    Section section = fourChords();

    toggleRepeat(section, kCommonTime, {});

    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 4, .passCount = kMinPassCount});
}

TEST_CASE("chords selected outside the repeat remove it", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 1});

    toggleRepeat(section, kCommonTime, std::vector<std::size_t>{2, 3});

    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a selection inside the repeat removes it", "[repeat]")
{
    const Section original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    Section section = original;

    toggleRepeat(section, kCommonTime, std::vector<std::size_t>{1, 2});

    CHECK(section.slots == original.slots);
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("no selection removes a repeat", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    toggleRepeat(section, kCommonTime, {});

    CHECK_FALSE(section.repeat.has_value());
}
