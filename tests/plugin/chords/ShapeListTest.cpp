// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ShapeList.h"

#include "GuitarTestData.h"
#include "TestHelpers.h"
#include "engine/guitar/instrument/Tuning.h"
#include "plugin/chords/SteppedIndex.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using testdata::chordOf;

namespace
{

constexpr std::size_t kShapeCount = 23;
constexpr std::size_t kLastShapeIndex = kShapeCount - 1;
const guitar::Shape kOpenC{{guitar::kMutedString, 3, 2, 0, 1, 0}};
const guitar::Shape kOpenAm{{guitar::kMutedString, 0, 2, 2, 1, 0}};
const guitar::Shape kOpenCOverE{{0, 3, 2, 0, 1, 0}};
const guitar::Shape kOpenCWithoutTopString{{guitar::kMutedString, 3, 2, 0, 1, guitar::kMutedString}};
const guitar::Shape kOpenCOverD{{guitar::kMutedString, guitar::kMutedString, 0, 0, 1, 0}};

ShapeListRequest requestForC()
{
    return {.slotIndex = 0, .chord = chordOf("C"), .currentShape = kOpenC, .context = {}};
}

ShapeListRequest requestForCWithoutTopString()
{
    return {.slotIndex = 0, .chord = chordOf("C"), .currentShape = kOpenCWithoutTopString, .context = {}};
}

ShapeListRequest requestForCOverE()
{
    return {.slotIndex = 0, .chord = chordOf("C/E"), .currentShape = kOpenCOverE, .context = {}};
}

ShapeListRequest requestForAm()
{
    return {.slotIndex = 1, .chord = chordOf("Am"), .currentShape = kOpenAm, .context = {}};
}

ShapeList listForC()
{
    return {.request = requestForC(),
            .shapes = {{.shape = kOpenC, .fingering = {}, .group = guitar::ShapeGroup::Common},
                       {.shape = kOpenCOverE, .fingering = {}, .group = guitar::ShapeGroup::OtherLibrary}}};
}

EditedChordShapes shapesOfC()
{
    EditedChordShapes shapes;
    shapes.setChord(requestForC(), false);
    shapes.setList(listForC());
    return shapes;
}

std::vector<guitar::Shape> shapesIn(const ShapeList& list)
{
    return list.shapes | std::views::transform(&guitar::ChordShape::shape) | std::ranges::to<std::vector>();
}

EditedChordShapes shapesOfCWithoutTopString()
{
    auto list = listForC();
    list.request = requestForCWithoutTopString();
    list.shapes.insert(list.shapes.begin(),
                       {.shape = kOpenCWithoutTopString, .fingering = {}, .group = guitar::ShapeGroup::Current});
    EditedChordShapes shapes;
    shapes.setChord(requestForCWithoutTopString(), false);
    shapes.setList(std::move(list));
    return shapes;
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

TEST_CASE("Known only leaves out other shapes that are not known", "[shape-list]")
{
    const auto shapes = shapesOfCWithoutTopString();

    const auto list = shapes.listForKnownShapesOnly({testdata::standardId(kOpenCOverE)});

    CHECK(shapesIn(list) == std::vector{kOpenCWithoutTopString, kOpenCOverE});
}

TEST_CASE("Known only keeps the pending and the original shape", "[shape-list]")
{
    auto shapes = shapesOfCWithoutTopString();
    shapes.setChord(requestForC(), true);

    CHECK(shapesIn(shapes.listForKnownShapesOnly({})) == std::vector{kOpenCWithoutTopString, kOpenC});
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

TEST_CASE("a chord's shapes are requested once", "[shape-list]")
{
    EditedChordShapes shapes;

    CHECK(shapes.setChord(requestForC(), false) == requestForC());
    CHECK(shapes.setChord(requestForC(), false) == std::nullopt);
    CHECK(shapes.list() == nullptr);

    shapes.setList(listForC());
    CHECK(shapes.setChord(requestForC(), false) == std::nullopt);
    CHECK(shapes.list() != nullptr);
}

TEST_CASE("another chord has no list until its own arrives", "[shape-list]")
{
    auto shapes = shapesOfC();

    CHECK(shapes.setChord(requestForAm(), false) == requestForAm());
    CHECK(shapes.list() == nullptr);

    shapes.setList({.request = requestForAm(), .shapes = {}});
    REQUIRE(shapes.list() != nullptr);
    CHECK(shapes.list()->request == requestForAm());
}

TEST_CASE("another chord gets its own list while the first one is being made", "[shape-list]")
{
    EditedChordShapes shapes;
    shapes.setChord(requestForC(), false);

    CHECK(shapes.setChord(requestForAm(), false) == requestForAm());
    shapes.setList(listForC());
    CHECK(shapes.list() == nullptr);
}

TEST_CASE("returning to a chord with a list ignores the other chord's list", "[shape-list]")
{
    auto shapes = shapesOfC();
    shapes.setChord(requestForAm(), false);

    CHECK(shapes.setChord(requestForC(), false) == std::nullopt);
    shapes.setList({.request = requestForAm(), .shapes = {}});

    REQUIRE(shapes.list() != nullptr);
    CHECK(shapes.list()->request == requestForC());
}

TEST_CASE("keeping or cancelling a pending shape keeps the list", "[shape-list]")
{
    auto shapes = shapesOfCWithoutTopString();
    shapes.setChord(requestForC(), true);

    SECTION("kept")
    {
        CHECK(shapes.setChord(requestForC(), false) == std::nullopt);
    }
    SECTION("cancelled")
    {
        CHECK(shapes.setChord(requestForCWithoutTopString(), false) == std::nullopt);
    }
    CHECK(shapes.list() != nullptr);
}

TEST_CASE("a pending shape becomes the original shape once kept", "[shape-list]")
{
    auto shapes = shapesOfC();

    shapes.setChord(requestForCOverE(), true);
    CHECK(shapes.originalShape() == kOpenC);

    shapes.setChord(requestForCOverE(), false);
    CHECK(shapes.originalShape() == kOpenCOverE);
}

TEST_CASE("cancelling after keeping another shape keeps the list", "[shape-list]")
{
    auto shapes = shapesOfCWithoutTopString();
    shapes.setChord(requestForC(), true);
    shapes.setChord(requestForC(), false);
    shapes.setChord(requestForCOverE(), true);

    CHECK(shapes.setChord(requestForC(), false) == std::nullopt);
    CHECK(shapes.list() != nullptr);
}

TEST_CASE("changing to another listed shape keeps the list", "[shape-list]")
{
    auto shapes = shapesOfC();

    CHECK(shapes.setChord(requestForCOverE(), false) == std::nullopt);
    CHECK(shapes.list() != nullptr);
}

TEST_CASE("returning to a chord with its own shape keeps the list", "[shape-list]")
{
    auto shapes = shapesOfCWithoutTopString();
    shapes.setChord(requestForAm(), false);

    CHECK(shapes.setChord(requestForCWithoutTopString(), false) == std::nullopt);
    CHECK(shapes.list() != nullptr);
}

TEST_CASE("a chord replaced by a listed shape drops the old chord's own shape", "[shape-list]")
{
    auto shapes = shapesOfCWithoutTopString();

    CHECK(shapes.setChord(requestForC(), false) == requestForC());
    CHECK(shapes.list() == nullptr);
}

TEST_CASE("undoing a kept shape keeps the list", "[shape-list]")
{
    auto shapes = shapesOfCWithoutTopString();
    shapes.setChord(requestForC(), true);
    shapes.setChord(requestForC(), false);

    CHECK(shapes.setChord(requestForCWithoutTopString(), false) == std::nullopt);
    CHECK(shapes.list() != nullptr);
}

TEST_CASE("going back to the original shape brings back an unnamed chord", "[shape-list]")
{
    const guitar::Profile fretboard;
    const progression::Chord unnamed{.midiNotes = progression::withShape(chordOf("C"), kOpenC, fretboard).midiNotes,
                                     .shape = kOpenC};

    CHECK(originalIfSameShape(progression::withShape(chordOf("C"), kOpenC, fretboard), unnamed, fretboard) == unnamed);
}

TEST_CASE("going back to the original shape brings back a chord without a saved shape", "[shape-list]")
{
    const guitar::Profile fretboard;
    const auto withSavedShape = progression::withShape(chordOf("C"), kOpenC, fretboard);
    auto original = withSavedShape;
    original.shape.reset();
    REQUIRE(progression::displayedShape(original, fretboard) == kOpenC);

    CHECK(originalIfSameShape(withSavedShape, original, fretboard) == original);
}

TEST_CASE("another shape replaces the original chord", "[shape-list]")
{
    const guitar::Profile fretboard;
    const auto original = progression::withShape(chordOf("C"), kOpenC, fretboard);
    const auto inversion = progression::withShape(chordOf("C"), kOpenCOverE, fretboard);

    CHECK(originalIfSameShape(inversion, original, fretboard) == inversion);
}

TEST_CASE("a shape with another chord note in the bass is an inversion", "[shape-list]")
{
    CHECK(inversionOf(chordOf("C"), kOpenCOverE, {}) == chordOf("C/E"));
    CHECK(inversionOf(chordOf("C/E"), kOpenCOverE, {}) == chordOf("C/E"));
}

TEST_CASE("a shape with the root in the bass is no inversion", "[shape-list]")
{
    CHECK_FALSE(inversionOf(chordOf("C"), kOpenC, {}));
    CHECK_FALSE(inversionOf(chordOf("C/E"), kOpenC, {}));
}

TEST_CASE("a shape with a bass from outside the chord is no inversion", "[shape-list]")
{
    CHECK_FALSE(inversionOf(chordOf("C/D"), kOpenCOverD, {}));
}
