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
    Section section =
        withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 4, .endings = {ending(1, {1})}});

    markEnding(section, 3, 1, {4});

    CHECK(section.repeat ==
          Repeat{.bodySlotCount = 2, .passCount = 4, .endings = {ending(1, {1}), ending(1, {4})}});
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
    Section section = withRepeat(
        fourChords(), {.bodySlotCount = 2, .passCount = 3, .endings = {ending(1, {1, 2}), ending(1, {3})}});

    setEndingPasses(section, 1, {2, 3});

    CHECK(section.repeat->endings == std::vector{ending(1, {1}), ending(1, {2, 3})});
}

TEST_CASE("an ending that loses its only pass becomes plain chords", "[repeat]")
{
    Section section{
        .slots = {slot("Em", 4.0), slot("C", 4.0), slot("G", 4.0), slot("D", 4.0), slot("B7", 4.0)},
        .repeat = Repeat{.passCount = 3, .endings = {ending(1, {1}), ending(1, {2}), ending(1, {3})}}};

    setEndingPasses(section, 2, {1, 3});

    CHECK(section.slots ==
          std::vector{slot("Em", 4.0), slot("G", 4.0), slot("D", 4.0), slot("C", 4.0), slot("B7", 4.0)});
    CHECK(section.repeat->endings == std::vector{ending(1, {2}), ending(1, {1, 3})});
}

TEST_CASE("a removed ending's chords follow the other endings", "[repeat]")
{
    Section section = withRepeat(fourChords(), {.passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});

    removeEnding(section, 0);

    CHECK(section.slots == std::vector{slot("Em", 4.0), slot("G", 4.0), slot("C", 4.0), slot("D", 4.0)});
    CHECK(section.repeat->endings == std::vector{ending(1, {2})});
}
