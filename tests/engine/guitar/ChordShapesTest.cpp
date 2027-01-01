// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/ChordShapes.h"

#include "GuitarTestData.h"
#include "engine/guitar/shapes/Ranking.h"

#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstdint>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

constexpr std::int32_t kCapoTwo = 2;
constexpr std::int32_t kUpTheNeckFret = 7;
const Shape kOpenA{{-1, 0, 2, 2, 2, 0}};
const Shape kEShapeA{{5, 7, 7, 6, 5, 5}};
const Shape kSmallEShapeA{{-1, -1, 7, 6, 5, 5}};
const Shape kEShapeF{{1, 3, 3, 2, 1, 1}};
const Shape kSmallEShapeF{{-1, -1, 3, 2, 1, 1}};
const Shape kSmallEShapeFWithOpenA{{-1, 0, 3, 2, 1, 1}};
const Shape kAShapeD{{-1, 5, 7, 7, 7, 5}};
const Shape kSmallAShapeD{{-1, -1, 7, 7, 7, 5}};
const Shape kSmallAShapeDWithOpenA{{-1, 0, 7, 7, 7, 5}};
const Shape kSmallDShapeF{{-1, -1, 3, 5, 6, 5}};
const Shape kDShapeFWithBarre{{-1, 3, 3, 5, 6, 5}};
const Shape kOpenBarreShapeA{{0, 4, 2, 2, 5, 5}};
const Shape kOpenBarreShapeAWithoutLowE{{-1, 4, 2, 2, 5, 5}};
const Shape kAShapeCSharpMinor{{-1, 4, 6, 6, 5, 4}};
const Shape kAShapeCSharpMinorWithLowE{{0, 4, 6, 6, 5, 4}};
const Shape kOpenAm{{-1, 0, 2, 2, 1, 0}};
const Shape kOpenAm7{{-1, 0, 2, 0, 1, 0}};
const Shape kEShapeAm{{5, 7, 7, 5, 5, 5}};
const Shape kOpenCsus2{{-1, 3, 0, 0, 3, 3}};
const Shape kEShapeGsus4{{3, 5, 5, 5, 3, 3}};
const Shape kAShapeCsus2{{-1, 3, 5, 5, 3, 3}};
const Shape kAShapeC6{{-1, 3, 5, 5, 5, 5}};
const Shape kOpenG6{{3, 2, 0, 0, 0, 0}};
const Shape kOpenEm{{0, 2, 2, 0, 0, 0}};
const Shape kOpenC{{-1, 3, 2, 0, 1, 0}};
const Shape kAShapeC{{-1, 3, 5, 5, 5, 3}};
const Shape kCShapeD{{-1, 5, 4, 2, 3, 2}};
const Shape kAShapeBm{{-1, 2, 4, 4, 3, 2}};
const Shape kSmallAShapeBm{{-1, -1, 4, 4, 3, 2}};
const Shape kSmallAShapeBmWithOpenA{{-1, 0, 4, 4, 3, 2}};
const Shape kEShapeBm{{7, 9, 9, 7, 7, 7}};
const Shape kAShapeBmWithoutTopString{{-1, 2, 4, 4, 3, -1}};
const Shape kOpenGInOpenGTuning{{-1, 0, 0, 0, 0, 0}};
const Shape kOpenAWithLowE{{0, 0, 2, 2, 2, 0}};
const Shape kOpenAWithoutLowStrings{{-1, -1, 2, 2, 2, 0}};
const Shape kGeneratedNearCopyOfOpenC{{0, 3, 2, 0, -1, -1}};
const Shape kOpenCWithLowG{{3, 3, 2, 0, 1, 0}};
const Shape kOpenD7{{-1, -1, 0, 2, 1, 2}};
const Shape kOpenBFlat6{{1, 1, 0, 0, 3, 3}};
const Shape kOpenBFlat6WithoutTopString{{1, 1, 0, 0, 3, -1}};
const Shape kOpenD7WithLowFSharp{{2, 0, 0, 2, 1, 2}};
const Shape kOpenCOverE{{0, 3, 2, 0, 1, 3}};
const Shape kOpenCOverEWithoutLowStrings{{-1, -1, 2, 0, 1, 3}};
const Shape kOpenEsus4{{0, 2, 2, 2, 0, 0}};
const Shape kOpenEsus4WithoutLowStrings{{-1, -1, 2, 2, 0, 0}};
const Shape kFourStringC{{-1, -1, 5, 5, 5, 0}};
const Shape kFiveStringC{{-1, 3, 5, 5, 5, 0}};
const Shape kOpenAWithLowEWithoutTopString{{0, 0, 2, 2, 2, -1}};
const std::array kLibraryNearCopiesOfOpenA{kOpenAWithLowE, kOpenAWithoutLowStrings};
const std::array kGeneratedNearCopiesOfOpenA{kOpenAWithLowEWithoutTopString, Shape{{0, 0, -1, 2, 2, 0}},
                                             Shape{{0, 0, 2, -1, 2, 0}}, Shape{{0, -1, 2, 2, 2, 0}},
                                             Shape{{-1, 0, 2, 2, 2, -1}}};

const std::vector<std::int32_t> kOpenAWithLowEWithoutTopStringFingers{0, 0, 1, 1, 1, 0};

struct BarreShapeVersions
{
    std::string chord;
    Shape fullShape;
    Shape shapeWithOpenString;
    Shape smallerShape;
};

std::vector<ChordShape> shapesFor(const std::string& chord, const std::optional<Shape>& currentShape = std::nullopt)
{
    return chordShapes(chordOf(chord), currentShape, defaultEntries(), libraryContext());
}

std::optional<ShapeGroup> groupOf(const std::vector<ChordShape>& listedShapes, const Shape& shape)
{
    const auto found = std::ranges::find(listedShapes, shape, &ChordShape::shape);
    return found == listedShapes.end() ? std::nullopt : std::optional(found->group);
}

bool isListed(const std::vector<ChordShape>& listedShapes, const Shape& shape)
{
    return std::ranges::contains(listedShapes, shape, &ChordShape::shape);
}

bool isVariedShape(const std::vector<ChordShape>& listedShapes, const Shape& shape)
{
    return std::ranges::contains(listedShapes | std::views::take(kMaxVariedShapes), shape, &ChordShape::shape);
}

bool isListedAfterVariedShapes(const std::vector<ChordShape>& listedShapes, const Shape& shape)
{
    return isListed(listedShapes, shape) && !isVariedShape(listedShapes, shape);
}

std::optional<std::int32_t> bassOf(const ChordShape& chordShape)
{
    return chordShape.shape.bassPitchClass(Profile{});
}

} // namespace

TEST_CASE("a chord without near-copies lists at most 24 shapes", "[chord-shapes]")
{
    CHECK(shapesFor("Cmaj7").size() == kMaxVariedShapes);
}

TEST_CASE("a chord lists its shapes in the same order every time", "[chord-shapes]")
{
    CHECK(shapesFor("C") == shapesFor("C"));
}

TEST_CASE("open shapes come first then standard barres then library then generated", "[chord-shapes]")
{
    const auto shapes = shapesFor("Am");

    REQUIRE(shapes.size() > kMaxVariedShapes);
    CHECK(shapes[0].shape == kOpenAm);
    CHECK(shapes[0].group == ShapeGroup::Common);
    CHECK(shapes[1].shape == kEShapeAm);
    CHECK(shapes[1].group == ShapeGroup::StandardBarre);
    CHECK(shapes[kMaxVariedShapes - 1].group == ShapeGroup::Generated);
    CHECK(std::ranges::is_sorted(shapes | std::views::take(kMaxVariedShapes), {}, &ChordShape::group));
}

TEST_CASE("only e and a shape barres are standard barre shapes", "[chord-shapes]")
{
    CHECK(groupOf(shapesFor("A"), kEShapeA) == ShapeGroup::StandardBarre);
    CHECK(groupOf(shapesFor("C"), kAShapeC) == ShapeGroup::StandardBarre);
    CHECK(groupOf(shapesFor("D"), kCShapeD) == ShapeGroup::OtherLibrary);
}

TEST_CASE("standard barre shapes go from the lowest fret up", "[chord-shapes]")
{
    const auto shapes = shapesFor("Bm");

    REQUIRE(groupOf(shapes, kEShapeBm) == ShapeGroup::StandardBarre);
    CHECK(shapes.front().shape == kAShapeBm);
}

TEST_CASE("a barre shape without its barre is another library shape", "[chord-shapes]")
{
    CHECK(groupOf(shapesFor("Bm"), kAShapeBmWithoutTopString) == ShapeGroup::OtherLibrary);
}

TEST_CASE("a barre shape with an open string is another library shape", "[chord-shapes]")
{
    const auto shapes = shapesFor("C#m");

    CHECK(groupOf(shapes, kAShapeCSharpMinor) == ShapeGroup::StandardBarre);
    CHECK(groupOf(shapes, kAShapeCSharpMinorWithLowE) == ShapeGroup::OtherLibrary);
}

TEST_CASE("shapes of am are not common or standard barre shapes of c6", "[chord-shapes]")
{
    const auto shapes = shapesFor("C6");

    CHECK(groupOf(shapes, kOpenAm7) == ShapeGroup::OtherLibrary);
    CHECK(groupOf(shapes, kEShapeAm) == ShapeGroup::OtherLibrary);
}

TEST_CASE("own library shapes come before those of a chord with the same notes", "[chord-shapes]")
{
    const auto c6 = shapesFor("C6");
    REQUIRE(isListed(c6, kAShapeC6));
    REQUIRE(isListed(c6, kOpenAm7));
    CHECK(std::ranges::find(c6, kAShapeC6, &ChordShape::shape) < std::ranges::find(c6, kOpenAm7, &ChordShape::shape));

    const auto g6 = shapesFor("G6");
    REQUIRE(isListed(g6, kOpenEm));
    CHECK(g6.front().shape == kOpenG6);
}

TEST_CASE("gsus4 starts from its own barre shapes and not from csus2", "[chord-shapes]")
{
    const auto shapes = shapesFor("Gsus4");

    CHECK(shapes.front().group == ShapeGroup::StandardBarre);
    CHECK(groupOf(shapes, kEShapeGsus4) == ShapeGroup::StandardBarre);
    CHECK(groupOf(shapes, kOpenCsus2) == ShapeGroup::OtherLibrary);
    CHECK(groupOf(shapes, kAShapeCsus2) == ShapeGroup::OtherLibrary);
}

TEST_CASE("generated shapes go from the easiest to the hardest", "[chord-shapes]")
{
    const auto chord = GENERATE(as<std::string>{}, "Am", "G", "G5");
    std::vector<double> difficulties;
    for (const auto& listed : shapesFor(chord))
    {
        if (listed.group == ShapeGroup::Generated)
        {
            difficulties.push_back(shapeDifficulty(listed.shape, listed.fingering, RankingWeights{}));
        }
    }

    REQUIRE(difficulties.size() > 1);
    CHECK(difficulties.front() < difficulties.back());
    CHECK(std::ranges::is_sorted(difficulties));
}

TEST_CASE("a library shape has its fingering from the library", "[chord-shapes]")
{
    const auto shapes = shapesFor("A");
    const auto* fingering = shippedShapes().fingeringFor(standardId(kEShapeA));
    REQUIRE(fingering != nullptr);

    const auto found = std::ranges::find(shapes, kEShapeA, &ChordShape::shape);

    REQUIRE(found != shapes.end());
    CHECK(found->fingering == *fingering);
}

TEST_CASE("no shape is listed twice", "[chord-shapes]")
{
    const auto chord = GENERATE(as<std::string>{}, "C", "F", "Bm", "G#m", "C6", "A", "Am");
    auto shapes = shapesFor(chord);

    std::ranges::sort(shapes, {}, &ChordShape::shape);

    CHECK(std::ranges::adjacent_find(shapes, {}, &ChordShape::shape) == shapes.end());
}

TEST_CASE("library near-copies of an open shape are listed after the other shapes", "[chord-shapes]")
{
    const auto shapes = shapesFor("A");

    REQUIRE(isListed(shapes, kOpenA));
    for (const auto& nearCopy : kLibraryNearCopiesOfOpenA)
    {
        CHECK(isListedAfterVariedShapes(shapes, nearCopy));
    }
}

TEST_CASE("generated near-copies of an open shape are left out", "[chord-shapes]")
{
    const auto aShapes = shapesFor("A");
    REQUIRE(isListed(aShapes, kOpenA));
    for (const auto& nearCopy : kGeneratedNearCopiesOfOpenA)
    {
        CHECK_FALSE(isListed(aShapes, nearCopy));
    }

    const auto cShapes = shapesFor("C");
    REQUIRE(isListed(cShapes, kOpenC));
    CHECK_FALSE(isListed(cShapes, kGeneratedNearCopyOfOpenC));
}

TEST_CASE("a generated shape is left out when a smaller version of it is listed", "[chord-shapes]")
{
    const auto shapes = shapesFor("C");

    REQUIRE(groupOf(shapes, kFourStringC) == ShapeGroup::Generated);
    CHECK_FALSE(isListed(shapes, kFiveStringC));
}

TEST_CASE("an open shape is listed next to a fuller version with another bass", "[chord-shapes]")
{
    const auto cShapes = shapesFor("C");
    CHECK(isVariedShape(cShapes, kOpenC));
    CHECK(isVariedShape(cShapes, kOpenCWithLowG));
    CHECK(groupOf(cShapes, kOpenCWithLowG) == ShapeGroup::OtherLibrary);

    const auto d7Shapes = shapesFor("D7");
    CHECK(isVariedShape(d7Shapes, kOpenD7));
    CHECK(isVariedShape(d7Shapes, kOpenD7WithLowFSharp));
    CHECK(groupOf(d7Shapes, kOpenD7WithLowFSharp) == ShapeGroup::OtherLibrary);
}

TEST_CASE("an open shape is listed after the others if a fuller one has its bass", "[chord-shapes]")
{
    const auto cShapes = shapesFor("C");
    CHECK(isListed(cShapes, kOpenCOverE));
    CHECK(isListedAfterVariedShapes(cShapes, kOpenCOverEWithoutLowStrings));

    const auto esus4Shapes = shapesFor("Esus4");
    CHECK(isListed(esus4Shapes, kOpenEsus4));
    CHECK(isListedAfterVariedShapes(esus4Shapes, kOpenEsus4WithoutLowStrings));
}

TEST_CASE("a fuller open shape takes the place of its smaller version", "[chord-shapes]")
{
    const auto shapes = shapesFor("Bb6");

    CHECK(shapes.front().shape == kOpenBFlat6);
    CHECK(isListedAfterVariedShapes(shapes, kOpenBFlat6WithoutTopString));
}

TEST_CASE("smaller versions of a barre shape are kept", "[chord-shapes]")
{
    const auto shapes = shapesFor("A");

    CHECK(isVariedShape(shapes, kEShapeA));
    CHECK(isVariedShape(shapes, kSmallEShapeA));
}

TEST_CASE("smaller barre shapes stay next to versions with an open string", "[chord-shapes]")
{
    const auto fShapes = shapesFor("F");
    REQUIRE(isVariedShape(fShapes, kEShapeF));
    REQUIRE(isVariedShape(fShapes, kSmallEShapeFWithOpenA));
    CHECK(isVariedShape(fShapes, kSmallEShapeF));

    const auto dShapes = shapesFor("D");
    REQUIRE(isVariedShape(dShapes, kAShapeD));
    REQUIRE(isVariedShape(dShapes, kSmallAShapeDWithOpenA));
    CHECK(isVariedShape(dShapes, kSmallAShapeD));
}

TEST_CASE("smaller versions of non-standard barre shapes are kept", "[chord-shapes]")
{
    const auto versions = GENERATE(values<BarreShapeVersions>({
        {"F", {{-1, 8, 7, 5, 6, 5}}, {{-1, 0, 7, 5, 6, 5}}, {{-1, -1, 7, 5, 6, 5}}},
        {"D", {{-1, 5, 4, 2, 3, 2}}, {{-1, 0, 4, 2, 3, 2}}, {{-1, -1, 4, 2, 3, 2}}},
        {"F6", {{-1, 5, 7, 7, 6, 5}}, {{-1, 0, 7, 7, 6, 5}}, {{-1, -1, 7, 7, 6, 5}}},
        {"Cdim7", {{-1, 3, 4, 5, 4, 5}}, {{-1, 0, 4, 5, 4, 5}}, {{-1, -1, 4, 5, 4, 5}}},
        {"Em7b5", {{3, -1, 2, 3, 3, 3}}, {{0, 1, 2, 3, 3, 3}}, {{-1, -1, 2, 3, 3, 3}}},
    }));
    const auto shapes = shapesFor(versions.chord);

    CAPTURE(versions.chord);
    REQUIRE(isVariedShape(shapes, versions.fullShape));
    REQUIRE(isVariedShape(shapes, versions.shapeWithOpenString));
    CHECK(isVariedShape(shapes, versions.smallerShape));
}

TEST_CASE("a smaller barre shape is kept when its full shape comes later", "[chord-shapes]")
{
    const auto shapes = shapesFor("F");

    const auto smallerShape = std::ranges::find(shapes, kSmallDShapeF, &ChordShape::shape);
    const auto fullShape = std::ranges::find(shapes, kDShapeFWithBarre, &ChordShape::shape);
    REQUIRE(fullShape != shapes.end());
    CHECK(smallerShape < fullShape);
}

TEST_CASE("a smaller barre shape that comes after 24 varied shapes is left out", "[chord-shapes]")
{
    const auto shapes = shapesFor("D6");

    REQUIRE(isListed(shapes, kAShapeBm));
    REQUIRE(isListed(shapes, kSmallAShapeBmWithOpenA));
    CHECK_FALSE(isListed(shapes, kSmallAShapeBm));
}

TEST_CASE("near-copies of a barre shape with an open string are listed last", "[chord-shapes]")
{
    const auto shapes = shapesFor("A");

    REQUIRE(isListed(shapes, kOpenBarreShapeA));
    CHECK(isListedAfterVariedShapes(shapes, kOpenBarreShapeAWithoutLowE));
}

TEST_CASE("common chords have shapes in open position and up the neck", "[chord-shapes]")
{
    const auto chord = GENERATE(as<std::string>{}, "C", "G", "D", "A", "E", "Am", "Em", "Dm");
    const auto shapes = shapesFor(chord);

    CHECK(std::ranges::any_of(shapes, [](const ChordShape& listed) { return listed.shape.usesOpenStrings(); }));
    CHECK(std::ranges::any_of(shapes, [](const ChordShape& listed)
                              { return listed.shape.lowestFret().value_or(0) >= kUpTheNeckFret; }));
}

TEST_CASE("a chord and its inversions have the same shapes", "[chord-shapes]")
{
    const auto shapes = shapesFor("C");
    const auto e = chordOf("E").root().pitchClass();
    const auto g = chordOf("G").root().pitchClass();

    CHECK(shapesFor("C/E") == shapes);
    CHECK(shapesFor("C/G") == shapes);
    CHECK(std::ranges::any_of(shapes, [&](const ChordShape& listed) { return bassOf(listed) == e; }));
    CHECK(std::ranges::any_of(shapes, [&](const ChordShape& listed) { return bassOf(listed) == g; }));
}

TEST_CASE("a bass from outside the chord only lists shapes with that bass", "[chord-shapes]")
{
    const auto shapes = shapesFor("C/D");

    REQUIRE_FALSE(shapes.empty());
    const auto d = chordOf("D").root().pitchClass();
    CHECK(std::ranges::all_of(shapes, [&](const ChordShape& listed) { return bassOf(listed) == d; }));
}

TEST_CASE("a current shape missing from the list comes first", "[chord-shapes]")
{
    const auto shapesWithoutCurrent = shapesFor("A");

    const auto shapes = shapesFor("A", kOpenAWithLowEWithoutTopString);

    REQUIRE(shapes.size() == shapesWithoutCurrent.size());
    CHECK(shapes.front().shape == kOpenAWithLowEWithoutTopString);
    CHECK(shapes.front().group == ShapeGroup::Current);
    CHECK(std::ranges::equal(shapes | std::views::take(kMaxVariedShapes) | std::views::drop(1),
                             shapesWithoutCurrent | std::views::take(kMaxVariedShapes - 1)));
    CHECK(std::ranges::equal(shapes | std::views::drop(kMaxVariedShapes),
                             shapesWithoutCurrent | std::views::drop(kMaxVariedShapes)));
}

TEST_CASE("an added current shape has a fingering", "[chord-shapes]")
{
    const auto shapes = shapesFor("A", kOpenAWithLowEWithoutTopString);

    CHECK(shapes.front().fingering.fingers == kOpenAWithLowEWithoutTopStringFingers);
}

TEST_CASE("a listed current shape keeps its place", "[chord-shapes]")
{
    const auto shape = GENERATE(kEShapeA, kOpenAWithLowE);

    CHECK(shapesFor("A", shape) == shapesFor("A"));
}

TEST_CASE("shapes follow the tuning", "[chord-shapes]")
{
    Profile profile;
    profile.tuning = tuningNamed("open-g");
    const auto context = libraryContext(profile);
    const auto* common = shippedCommonShapes().listFor(profile.tuning);
    REQUIRE(common != nullptr);

    const auto shapes = chordShapes(chordOf("G"), std::nullopt, libraryEntries(context, *common), context);

    REQUIRE_FALSE(shapes.empty());
    CHECK(shapes.front().shape == kOpenGInOpenGTuning);
    CHECK(std::ranges::all_of(shapes, [&](const ChordShape& listed)
                              { return playsChord(listed.shape, chordOf("G"), context); }));
}

TEST_CASE("shapes follow the capo", "[chord-shapes]")
{
    Profile profile;
    profile.capo = kCapoTwo;
    const auto context = libraryContext(profile);

    const auto shapes = chordShapes(chordOf("D"), std::nullopt, standardEntries(context), context);

    REQUIRE_FALSE(shapes.empty());
    CHECK(shapes.front().shape == kOpenC);
    CHECK(std::ranges::all_of(shapes, [&](const ChordShape& listed)
                              { return playsChord(listed.shape, chordOf("D"), context); }));
}
