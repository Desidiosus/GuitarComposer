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
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar), slot("G", kCommonTimeBar),
                              slot("D", kCommonTimeBar), slot("B7", kCommonTimeBar)},
                    .repeat = Repeat{.passCount = 3, .endings = {ending(1, {1}), ending(1, {2}), ending(1, {3})}}};

    setEndingPasses(section, 2, {1, 3});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar), slot("D", kCommonTimeBar),
                                       slot("C", kCommonTimeBar), slot("B7", kCommonTimeBar)});
    CHECK(section.repeat->endings == std::vector{ending(1, {2}), ending(1, {1, 3})});
}

TEST_CASE("a removed ending's chords follow the other endings", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});

    removeEnding(section, 0);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar), slot("C", kCommonTimeBar),
                                       slot("D", kCommonTimeBar)});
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

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar), slot("D", kCommonTimeBar),
                                       slot("C", kCommonTimeBar)});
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

TEST_CASE("a repeat fits only when it stays inside its section", "[repeat]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = 2, .endings = {ending(1, {1})}};

    CHECK(fitsSection(repeat, 4));
    CHECK_FALSE(fitsSection(repeat, 3));
}

TEST_CASE("a repeat with broken passes or counts does not fit", "[repeat]")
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

    CHECK(fitsSection(good, 8));
    for (const auto& broken : {shared, outOfRange, noPasses, emptyEnding, emptyBody, tooManyPasses})
    {
        CHECK_FALSE(fitsSection(broken, 8));
    }
}
