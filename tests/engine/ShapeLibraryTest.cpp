// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/ShapeLibrary.h"

#include "GuitarTestData.h"
#include "engine/guitar/Profile.h"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

std::string shapesJson(const std::string& entries)
{
    return R"({"format": "guitarcomposer.shapes", "version": 1, "shapes": [)" + entries + "]}";
}

struct Fields
{
    std::string quality = R"("maj")";
    std::string tuning = R"("standard")";
    std::string frets = "[0, 2, 2, 1, 0, 0]";
    std::string fingers = "[1, 3, 4, 2, 1, 1]";
    std::string openFingers = "[0, 2, 3, 1, 0, 0]";
    std::string barres = "[0, 0, 0, 0, 0, 0]";
    std::string rootString = "0";
};

std::string entry(const Fields& fields)
{
    return R"({"quality": )" + fields.quality + R"(, "tuning": )" + fields.tuning + R"(, "frets": )" +
           fields.frets + R"(, "fingers": )" + fields.fingers + R"(, "openFingers": )" + fields.openFingers +
           R"(, "barres": )" + fields.barres + R"(, "rootString": )" + fields.rootString +
           R"(, "movable": true})";
}

theory::LoadError loadErrorOf(const std::string& entries)
{
    const auto loaded = ShapeLibrary::fromJson(shapesJson(entries), shippedTunings(), shippedCatalogue());
    REQUIRE_FALSE(loaded.has_value());
    return loaded.error();
}

} // namespace

TEST_CASE("the shipped library holds every reference shape", "[library][data]")
{
    CHECK(shippedShapes().shapes().size() == 1179);
}

TEST_CASE("library shapes are familiar where they stand and up the neck if movable", "[library]")
{
    const auto& library = shippedShapes();
    const auto standard = standardTuning();
    CHECK(library.isFamiliar(ShapeKey::of(Shape{{0, 2, 2, 1, 0, 0}}, standard)));
    CHECK(library.isFamiliar(ShapeKey::of(Shape{{5, 7, 7, 6, 5, 5}}, standard)));
    CHECK(library.isFamiliar(ShapeKey::of(Shape{{kMutedString, 3, 2, 3, 1, 0}}, standard)));
    CHECK_FALSE(library.isFamiliar(ShapeKey::of(Shape{{kMutedString, 5, 4, 5, 3, 2}}, standard)));
    CHECK_FALSE(library.isFamiliar(ShapeKey::of(Shape{{0, 2, 2, 1, 0, 0}}, tuningNamed("drop-d"))));
}

TEST_CASE("a familiar shape keeps its stored fingering", "[library]")
{
    const auto* openE =
        shippedShapes().fingeringFor(ShapeKey::of(Shape{{0, 2, 2, 1, 0, 0}}, standardTuning()));
    REQUIRE(openE != nullptr);
    CHECK(openE->fingers == std::vector{0, 2, 3, 1, 0, 0});
    CHECK(openE->barres.empty());

    const auto* eShape =
        shippedShapes().fingeringFor(ShapeKey::of(Shape{{3, 5, 5, 4, 3, 3}}, standardTuning()));
    REQUIRE(eShape != nullptr);
    CHECK(eShape->fingers == std::vector{1, 3, 4, 2, 1, 1});
    CHECK(eShape->barres == std::vector{Barre{.firstString = 0, .lastString = 5, .finger = 1}});
}

TEST_CASE("a barre with a shorter barre nested inside it keeps its full width", "[library]")
{
    const auto* fingering =
        shippedShapes().fingeringFor(ShapeKey::of(Shape{{4, 6, 5, 5, 4, 6}}, standardTuning()));
    REQUIRE(fingering != nullptr);
    CHECK(fingering->barres == std::vector{Barre{.firstString = 0, .lastString = 4, .finger = 1},
                                           Barre{.firstString = 2, .lastString = 3, .finger = 2}});
}

TEST_CASE("an added open chord-tone string keeps a familiar shape familiar", "[library]")
{
    const auto standard = standardTuning();
    const auto* fingering =
        shippedShapes().fingeringFor(ShapeKey::of(Shape{{0, 2, 2, kMutedString, kMutedString, 0}}, standard));
    REQUIRE(fingering != nullptr);
    CHECK(fingering->fingers == std::vector{0, 2, 3, 0, 0, 0});
    CHECK(fingering->barres.empty());
}

TEST_CASE("an added open string outside the chord does not make a shape familiar", "[library]")
{
    const auto standard = standardTuning();
    CHECK(shippedShapes().isFamiliar(
        ShapeKey::of(Shape{{0, 2, 2, kMutedString, kMutedString, kMutedString}}, standard)));
    CHECK_FALSE(
        shippedShapes().isFamiliar(ShapeKey::of(Shape{{0, 2, 2, 0, kMutedString, kMutedString}}, standard)));
}

TEST_CASE("an added open string below the lowest sounding one is not familiar", "[library]")
{
    const auto standard = standardTuning();
    CHECK(
        shippedShapes().isFamiliar(ShapeKey::of(Shape{{kMutedString, kMutedString, 0, 2, 1, 2}}, standard)));
    CHECK_FALSE(shippedShapes().isFamiliar(ShapeKey::of(Shape{{kMutedString, 0, 0, 2, 1, 2}}, standard)));
}

TEST_CASE("an open-string extension never replaces the fingering of a real entry", "[library]")
{
    const std::string noBarres = "[-1, -1, -1, -1, -1, -1]";
    const auto extendable = entry({.frets = "[0, 2, 2, 1, -1, -1]",
                                   .fingers = "[0, 2, 3, 1, 0, 0]",
                                   .openFingers = "[0, 2, 3, 1, 0, 0]",
                                   .barres = noBarres});
    const auto real = entry({.openFingers = "[0, 3, 2, 1, 0, 0]", .barres = noBarres});
    const auto library =
        ShapeLibrary::fromJson(shapesJson(extendable + "," + real), shippedTunings(), shippedCatalogue());
    REQUIRE(library.has_value());

    const auto* fingering = library->fingeringFor(ShapeKey::of(Shape{{0, 2, 2, 1, 0, 0}}, standardTuning()));
    REQUIRE(fingering != nullptr);
    CHECK(fingering->fingers == std::vector{0, 3, 2, 1, 0, 0});
}

TEST_CASE("a moved movable shape with an open string added is not familiar", "[library]")
{
    const auto library = ShapeLibrary::fromJson(shapesJson(entry({.frets = "[0, -1, 2, 1, 0, 0]",
                                                                  .fingers = "[1, 0, 4, 2, 1, 1]",
                                                                  .openFingers = "[0, 0, 2, 1, 0, 0]",
                                                                  .barres = "[-1, -1, -1, -1, -1, -1]"})),
                                                shippedTunings(), shippedCatalogue());
    REQUIRE(library.has_value());

    const auto standard = standardTuning();
    CHECK(library->isFamiliar(ShapeKey::of(Shape{{1, kMutedString, 3, 2, 1, 1}}, standard)));
    CHECK_FALSE(library->isFamiliar(ShapeKey::of(Shape{{1, 0, 3, 2, 1, 1}}, standard)));
}

TEST_CASE("every reference shape can be fingered and three in four match it exactly", "[library][fingering]")
{
    int compared = 0;
    int matched = 0;
    for (const auto& shape : shippedShapes().shapes())
    {
        const auto compare = [&](const Shape& placed, const Fingering& stored)
        {
            INFO(shape.quality << " " << formatShape(placed));
            const auto computed = fingerShape(placed, kHandFingers);
            REQUIRE(computed.has_value());
            ++compared;
            matched += computed->fingers == stored.fingers ? 1 : 0;
        };
        compare(shape.shape, shape.openFingering);
        if (shape.movable)
        {
            compare(shape.shape.movedBy(1), shape.movedFingering);
        }
    }
    CHECK(compared > 300);
    CHECK(matched * 4 >= compared * 3);
}

TEST_CASE("the shape loader reports the offending path", "[library]")
{
    CHECK(ShapeLibrary::fromJson(shapesJson(entry({})), shippedTunings(), shippedCatalogue()).has_value());

    CHECK(loadErrorOf(entry({.quality = R"("nope")"})).path == "shapes[0].quality");
    CHECK(loadErrorOf(entry({.tuning = R"("nope")"})).path == "shapes[0].tuning");
    CHECK(loadErrorOf(entry({.frets = "[0, 2, 2, 1, 0]"})).path == "shapes[0].frets");
    CHECK(loadErrorOf(entry({.frets = "[0, 2, 25, 1, 0, 0]"})).path == "shapes[0].frets[2]");
    CHECK(loadErrorOf(entry({.fingers = "[1, 3, 5, 2, 1, 1]"})).path == "shapes[0].fingers[2]");
    CHECK(loadErrorOf(entry({.frets = "[0, 2, 18446744073709551615, 1, 0, 0]"})).path ==
          "shapes[0].frets[2]");
    CHECK(loadErrorOf(entry({.frets = "[-1, 2, 2, 1, 0, 0]"})).path == "shapes[0]");
    CHECK(loadErrorOf(entry({.rootString = "6"})).path == "shapes[0].rootString");
}
