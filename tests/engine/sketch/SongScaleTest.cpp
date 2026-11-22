// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/SongScale.h"

#include "SketchTestData.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <string_view>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

Section sectionOf(const std::initializer_list<std::string_view> symbols)
{
    Section section{.id = newSectionId()};
    for (const auto symbol : symbols)
    {
        section.slots.push_back(slot(symbol, kCommonTimeBar));
    }
    return section;
}

Sketch sketchOf(const std::initializer_list<Section> sections)
{
    return {.scale = std::nullopt, .sections = sections};
}

const theory::Scale kCMajor = key(theory::Letter::C, 0, "major");
const theory::Scale kAMinor = key(theory::Letter::A, 0, "aeolian");
const theory::Scale kDDorian = key(theory::Letter::D, 0, "dorian");

} // namespace

TEST_CASE("an empty sketch has no song scale", "[song-scale]")
{
    CHECK_FALSE(songScale(Sketch{}, shippedCatalogue()).has_value());
}

TEST_CASE("C F G C detects C major", "[song-scale]")
{
    CHECK(songScale(sketchOf({sectionOf({"C", "F", "G", "C"})}), shippedCatalogue()) == kCMajor);
}

TEST_CASE("Am F C G detects A minor", "[song-scale]")
{
    CHECK(songScale(sketchOf({sectionOf({"Am", "F", "C", "G"})}), shippedCatalogue()) == kAMinor);
}

TEST_CASE("detection reads every section", "[song-scale]")
{
    CHECK(songScale(sketchOf({sectionOf({"Am", "F"}), sectionOf({"C", "G"})}), shippedCatalogue()) == kAMinor);
}

TEST_CASE("a minor four reads as harmonic major", "[song-scale]")
{
    const auto cHarmonicMajor = key(theory::Letter::C, 0, "harmonic-major");
    CHECK(songScale(sketchOf({sectionOf({"C", "Fm", "C", "G"})}), shippedCatalogue()) == cHarmonicMajor);
}

TEST_CASE("a flat seven chord reads as mixolydian", "[song-scale]")
{
    const auto cMixolydian = key(theory::Letter::C, 0, "mixolydian");
    CHECK(songScale(sketchOf({sectionOf({"C", "Bb", "F", "C"})}), shippedCatalogue()) == cMixolydian);
}

TEST_CASE("the scale holding the most notes wins over the first chord", "[song-scale]")
{
    const auto gSharpPersian = key(theory::Letter::G, 1, "persian");
    CHECK(songScale(sketchOf({sectionOf({"E", "G", "A", "C"})}), shippedCatalogue()) == gSharpPersian);
}

TEST_CASE("a picked scale wins over the chords", "[song-scale]")
{
    auto sketch = sketchOf({sectionOf({"C", "F", "G", "C"})});
    sketch.scale = kDDorian;

    CHECK(songScale(sketch, shippedCatalogue()) == kDDorian);
}

TEST_CASE("rests are skipped", "[song-scale]")
{
    auto withRest = sectionOf({"C", "F", "G", "C"});
    withRest.slots.insert(withRest.slots.begin() + 1, noChord(kCommonTimeBar));
    CHECK(songScale(sketchOf({withRest}), shippedCatalogue()) == kCMajor);

    const auto restsOnly = sketchOf({Section{.slots = {noChord(kCommonTimeBar), noChord(kCommonTimeBar)}}});
    CHECK_FALSE(songScale(restsOnly, shippedCatalogue()).has_value());
}

TEST_CASE("material can come from chosen sections", "[song-scale]")
{
    const auto minor = sectionOf({"Am", "F", "C", "G"});
    const auto major = sectionOf({"C", "F", "G", "C"});
    const auto sketch = sketchOf({minor, major});
    const std::array chosen{major.id};

    CHECK(detectedScale(materialOf(sketch, chosen, shippedCatalogue()), shippedCatalogue()) == kCMajor);
}
