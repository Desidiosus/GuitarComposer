// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ShapeList.h"

#include "TestHelpers.h"
#include "engine/guitar/instrument/Tuning.h"
#include "plugin/chords/SteppedIndex.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using testdata::chordOf;

namespace
{

constexpr std::size_t kShapeCount = 23;
constexpr std::size_t kLastShapeIndex = kShapeCount - 1;
const guitar::Shape kOpenC{{guitar::kMutedString, 3, 2, 0, 1, 0}};
const guitar::Shape kOpenCOverE{{0, 3, 2, 0, 1, 0}};
const guitar::Shape kOpenCWithoutTopString{{guitar::kMutedString, 3, 2, 0, 1, guitar::kMutedString}};

ShapeList listForC()
{
    return {.request = {.slotIndex = 0, .chord = chordOf("C"), .currentShape = kOpenC, .context = {}},
            .shapes = {{.shape = kOpenC, .fingering = {}, .group = guitar::ShapeGroup::Common},
                       {.shape = kOpenCOverE, .fingering = {}, .group = guitar::ShapeGroup::OtherLibrary}}};
}

} // namespace

TEST_CASE("shape stepping loops past both ends", "[shape-list]")
{
    CHECK(steppedIndex(0, -1, kShapeCount) == kLastShapeIndex);
    CHECK(steppedIndex(kLastShapeIndex, 1, kShapeCount) == 0);
    CHECK(steppedIndex(1, 1, kShapeCount) == 2);
}

TEST_CASE("stepping from a shape off the list starts at an end", "[shape-list]")
{
    CHECK(steppedIndex(std::nullopt, 1, kShapeCount) == 0);
    CHECK(steppedIndex(std::nullopt, -1, kShapeCount) == kLastShapeIndex);
}

TEST_CASE("the shape count text starts with a listed shape's number", "[shape-list]")
{
    CHECK(shapeCountText(0, kShapeCount) == "1 of 23");
    CHECK(shapeCountText(std::nullopt, kShapeCount) == "23 shapes");
    CHECK(shapeCountText(std::nullopt, 1) == "1 shape");
}

TEST_CASE("an inversion from the list keeps the list", "[shape-list]")
{
    const auto list = listForC();

    CHECK(list.covers({.slotIndex = 0, .chord = chordOf("C/E"), .currentShape = kOpenCOverE, .context = {}}));
    CHECK(list.indexOf(kOpenCOverE) == 1);
}

TEST_CASE("a shape off the list needs a new list", "[shape-list]")
{
    CHECK_FALSE(listForC().covers(
        {.slotIndex = 0, .chord = chordOf("C"), .currentShape = kOpenCWithoutTopString, .context = {}}));
}

TEST_CASE("another chord needs a new list", "[shape-list]")
{
    CHECK_FALSE(listForC().covers({.slotIndex = 0, .chord = chordOf("Am"), .currentShape = kOpenC, .context = {}}));
}

TEST_CASE("a bass from outside the chord needs its own list", "[shape-list]")
{
    CHECK_FALSE(listForC().covers({.slotIndex = 0, .chord = chordOf("C/D"), .currentShape = kOpenC, .context = {}}));
}

TEST_CASE("the same chord in another slot needs its own list", "[shape-list]")
{
    CHECK_FALSE(listForC().covers({.slotIndex = 1, .chord = chordOf("C"), .currentShape = kOpenC, .context = {}}));
}

TEST_CASE("another tuning or capo needs a new list", "[shape-list]")
{
    guitar::LibraryContext withCapo;
    withCapo.profile.capo = 2;
    guitar::LibraryContext dropD;
    dropD.profile.tuning = guitar::parseTuning("D2 A2 D3 G3 B3 E4").value();

    CHECK_FALSE(
        listForC().covers({.slotIndex = 0, .chord = chordOf("C"), .currentShape = kOpenC, .context = withCapo}));
    CHECK_FALSE(listForC().covers({.slotIndex = 0, .chord = chordOf("C"), .currentShape = kOpenC, .context = dropD}));
}

TEST_CASE("a chord without a shape keeps the list", "[shape-list]")
{
    CHECK(listForC().covers({.slotIndex = 0, .chord = chordOf("C"), .currentShape = std::nullopt, .context = {}}));
}
