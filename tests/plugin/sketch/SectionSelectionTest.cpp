// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/SectionSelection.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

using guitarcomposer::sketch::Section;
using guitarcomposer::sketch::SectionId;
using guitarcomposer::sketch::Sketch;

Section withChords(const std::string& name)
{
    auto section = fourChords();
    section.name = name;
    return section;
}

Section withRests(const std::string& name)
{
    return {.name = name, .slots = {noChord(kCommonTimeBarBeats)}};
}

Sketch sketchOf(std::vector<Section> sections)
{
    return withSectionIds({.sections = std::move(sections)});
}

SectionId idAt(const Sketch& sketch, const std::size_t index)
{
    return sketch.sections[index].id;
}

Sketch withoutSection(Sketch sketch, const std::size_t index)
{
    sketch.sections.erase(sketch.sections.begin() + static_cast<std::ptrdiff_t>(index));
    return sketch;
}

} // namespace

TEST_CASE("ctrl+click adds and removes a tab", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(sketch, 0);
    const auto b = idAt(sketch, 1);

    const auto added = toggledSelection({a}, b, a);
    CHECK(added == std::vector{a, b});
    CHECK(toggledSelection(added, b, a) == std::vector{a});
}

TEST_CASE("the current section stays selected", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(sketch, 0);

    CHECK(toggledSelection({a}, a, a) == std::vector{a});
}

TEST_CASE("deleted sections leave the selection", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(sketch, 0);
    const auto b = idAt(sketch, 1);

    CHECK(stillSelected({a, b}, withoutSection(sketch, 1), a) == std::vector{a});
}

TEST_CASE("opening an unselected tab elsewhere resets the selection", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus"), withChords("Bridge")});
    const auto a = idAt(sketch, 0);
    const auto b = idAt(sketch, 1);
    const auto c = idAt(sketch, 2);

    CHECK(stillSelected({a, b}, sketch, c) == std::vector{c});
    CHECK(stillSelected({a, b}, sketch, b) == std::vector{a, b});
}

TEST_CASE("deleted sections drop out of a section list", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus")});
    const auto b = idAt(sketch, 1);

    CHECK(existingSections({b}, sketch) == std::vector{b});
    CHECK(existingSections({b}, withoutSection(sketch, 1)).empty());
}

TEST_CASE("selected needs two tabs and chords", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(sketch, 0);
    const auto b = idAt(sketch, 1);

    CHECK_FALSE(availableDetectSources(sketch, a, {a}).selected);
    CHECK(availableDetectSources(sketch, a, {a, b}).selected);
}

TEST_CASE("sections with only rests can't be detected from", "[section-selection]")
{
    const auto sketch = sketchOf({withRests("Intro"), withChords("Verse")});
    const auto a = idAt(sketch, 0);

    CHECK(availableDetectSources(sketch, a, {a}) ==
          AvailableDetectSources{.current = false, .selected = false, .all = true});

    const auto silent = sketchOf({withRests("Intro"), withRests("Outro")});
    const auto c = idAt(silent, 0);
    const auto d = idAt(silent, 1);
    CHECK(availableDetectSources(silent, c, {c, d}) == AvailableDetectSources{});
}

TEST_CASE("current reads only the current section", "[section-selection]")
{
    const auto sketch = sketchOf({withRests("Intro"), withChords("Verse")});
    const auto a = idAt(sketch, 0);
    const auto b = idAt(sketch, 1);

    CHECK(availableDetectSources(sketch, a, {a, b}) ==
          AvailableDetectSources{.current = false, .selected = true, .all = true});
}

TEST_CASE("each source names its sections", "[section-selection]")
{
    const auto sketch = sketchOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(sketch, 0);
    const auto b = idAt(sketch, 1);

    CHECK(detectSections(DetectSource::Current, a, {a, b}) == std::vector{a});
    CHECK(detectSections(DetectSource::Selected, a, {a, b}) == std::vector{a, b});
    CHECK(detectSections(DetectSource::All, a, {a, b}).empty());
}

TEST_CASE("the ranking text names the sections the scales fit best", "[section-selection]")
{
    CHECK(rankingText({}) == "Best fit for all sections");
    const std::vector<std::string> names{"Verse", "Chorus"};
    CHECK(rankingText(names) == "Best fit for Verse, Chorus");
}
