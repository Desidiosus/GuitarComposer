// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Sketch.h"

#include "SketchTestData.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

Sketch sketchOf(std::vector<Section> sections)
{
    return withSectionIds(
        {.scale = key(theory::Letter::E, theory::kNatural, "aeolian"), .sections = std::move(sections)});
}

std::vector<std::string> namesOf(const Sketch& sketch)
{
    return sketch.sections | std::views::transform(&Section::name) | std::ranges::to<std::vector>();
}

} // namespace

TEST_CASE("a duplicate is a numbered copy right after the original", "[sketch]")
{
    const Section verse{.name = "Verse", .role = SectionRole::Verse, .moods = {"dark"}, .slots = {slot("Em", 4.0)}};
    auto sketch = sketchOf({{.name = "Intro"}, verse, {.name = "Chorus"}});

    const auto copyIndex = duplicateSection(sketch, 1);

    REQUIRE(copyIndex == 2);
    CHECK(namesOf(sketch) == std::vector<std::string>{"Intro", "Verse", "Verse 2", "Chorus"});
    auto copy = sketch.sections[*copyIndex];
    CHECK(copy.id != sketch.sections[1].id);
    copy.name = verse.name;
    CHECK(copy == verse);
}

TEST_CASE("a duplicate of a longest name stays within the limit", "[sketch]")
{
    const std::string longest(kMaxSectionNameLength, 'a');
    auto sketch = sketchOf({{.name = longest}});

    duplicateSection(sketch, 0);

    CHECK(sketch.sections[1].name == std::string(kMaxSectionNameLength - 2, 'a') + " 2");
}

TEST_CASE("a duplicate name truncated at a space keeps one space", "[sketch]")
{
    const std::string word(kMaxSectionNameLength - 3, 'a');
    auto sketch = sketchOf({{.name = word + " xy"}});

    duplicateSection(sketch, 0);

    CHECK(sketch.sections[1].name == word + " 2");
}

TEST_CASE("a duplicate skips numbers already in use", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Verse"}, {.name = "Verse 2"}});

    duplicateSection(sketch, 1);
    duplicateSection(sketch, 0);

    CHECK(namesOf(sketch) == std::vector<std::string>{"Verse", "Verse 4", "Verse 2", "Verse 3"});
}

TEST_CASE("a duplicate counts up from the original's number", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Verse 5"}, {.name = "Take 2"}, {.name = "Take 3"}});

    duplicateSection(sketch, 0);
    duplicateSection(sketch, 2);

    CHECK(namesOf(sketch) == std::vector<std::string>{"Verse 5", "Verse 6", "Take 2", "Take 4", "Take 3"});
}

TEST_CASE("a name that is only a number counts up like a numbered name", "[sketch]")
{
    auto sketch = sketchOf({{.name = "7"}, {.name = ""}});

    duplicateSection(sketch, 0);
    duplicateSection(sketch, 2);

    CHECK(namesOf(sketch) == std::vector<std::string>{"7", "8", "", "2"});
}

TEST_CASE("duplicating a missing section changes nothing", "[sketch]")
{
    const auto original = sketchOf({{.name = "Verse"}});
    auto sketch = original;

    CHECK_FALSE(duplicateSection(sketch, 1).has_value());
    CHECK(sketch == original);
}

TEST_CASE("a new sketch has no scale and one empty section 1", "[sketch]")
{
    const Sketch sketch;

    CHECK_FALSE(sketch.scale.has_value());
    REQUIRE(sketch.sections.size() == 1);
    CHECK(sketch.sections.front() == Section{.name = "Section 1"});
}

TEST_CASE("a new section takes the lowest free number", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Section 1"}, {.name = "Verse"}, {.name = "Section 3"}});

    CHECK(addSection(sketch) == 3);
    CHECK(namesOf(sketch) == std::vector<std::string>{"Section 1", "Verse", "Section 3", "Section 2"});
}

TEST_CASE("a new section is empty and goes last", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Verse", .slots = {slot("Em", 4.0)}}});

    addSection(sketch);

    REQUIRE(sketch.sections.size() == 2);
    CHECK(isCleared(sketch.sections.back()));
}

TEST_CASE("adding to a full sketch changes nothing", "[sketch]")
{
    auto sketch = sketchOf(std::vector(kMaxSections, Section{.name = "Verse"}));
    const auto original = sketch;

    CHECK_FALSE(addSection(sketch).has_value());
    CHECK(sketch == original);
}

TEST_CASE("deleting removes only that section", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Intro"}, {.name = "Verse"}, {.name = "Chorus"}});

    CHECK(deleteSection(sketch, 1));
    CHECK(namesOf(sketch) == std::vector<std::string>{"Intro", "Chorus"});
}

TEST_CASE("the last section can't be deleted", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Verse"}});
    const auto original = sketch;

    CHECK_FALSE(deleteSection(sketch, 0));
    CHECK(sketch == original);
}

TEST_CASE("deleting a missing section changes nothing", "[sketch]")
{
    auto sketch = sketchOf({{.name = "Verse"}, {.name = "Chorus"}});
    const auto original = sketch;

    CHECK_FALSE(deleteSection(sketch, 5));
    CHECK(sketch == original);
}

TEST_CASE("duplicating in a full sketch changes nothing", "[sketch]")
{
    auto sketch = sketchOf(std::vector(kMaxSections, Section{.name = "Verse"}));
    const auto original = sketch;

    CHECK(isFull(sketch));
    CHECK_FALSE(duplicateSection(sketch, 0).has_value());
    CHECK(sketch == original);
}

TEST_CASE("an edit inside a section reports that section", "[sketch]")
{
    const auto before = sketchOf({{.name = "Intro"}, {.name = "Verse"}});
    auto after = before;
    after.sections[1].role = SectionRole::Verse;

    CHECK(changedSection(before, after) == ChangedSection{.id = before.sections[1].id, .index = 1});
}

TEST_CASE("an added section is reported where it was added", "[sketch]")
{
    const auto before = sketchOf({{.name = "Intro"}, {.name = "Chorus"}});
    auto after = before;
    duplicateSection(after, 0);

    CHECK(changedSection(before, after) == ChangedSection{.id = after.sections[1].id, .index = 1});
}

TEST_CASE("a removed section is reported where it was", "[sketch]")
{
    const auto before = sketchOf({{.name = "Intro"}, {.name = "Verse"}, {.name = "Chorus"}});
    auto after = before;
    deleteSection(after, 1);

    CHECK(changedSection(before, after) == ChangedSection{.id = before.sections[1].id, .index = 1});
}

TEST_CASE("a key change reports no section", "[sketch]")
{
    const auto before = sketchOf({{.name = "Intro"}});
    auto after = before;
    after.scale.reset();

    CHECK_FALSE(changedSection(before, after).has_value());
}

TEST_CASE("only sections in an edited sketch get an id", "[sketch]")
{
    CHECK(Section{}.id == SectionId{});
    CHECK(Sketch{}.sections.front().id == SectionId{});

    auto sketch = newSketch();
    addSection(sketch);

    CHECK(sketch.sections[0].id != SectionId{});
    CHECK(sketch.sections[1].id != SectionId{});
    CHECK(sketch.sections[0].id != sketch.sections[1].id);
}

TEST_CASE("chords in included sections come in order without rests", "[sketch]")
{
    const auto sketch = sketchOf(
        {{.name = "Verse",
          .slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}},
         {.name = "Chorus", .slots = {slot("G", kCommonTimeBarBeats)}},
         {.name = "Bridge"}});
    const auto chorus = std::array{sketch.sections[1].id};

    CHECK(chordsIn(sketch, {}) == std::vector{*slot("Em", kCommonTimeBarBeats).chord,
                                              *slot("C", kCommonTimeBarBeats).chord,
                                              *slot("G", kCommonTimeBarBeats).chord});
    CHECK(chordsIn(sketch, chorus) == std::vector{*slot("G", kCommonTimeBarBeats).chord});
}

TEST_CASE("an added section with a taken name gets the next number", "[sketch]")
{
    Sketch sketch;

    const auto first = addSection(sketch, Section{.name = "riff"});
    const auto second = addSection(sketch, Section{.name = "riff"});

    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(sketch.sections[*second].name == "riff 2");
    CHECK(sketch.sections[*first].id != SectionId{});
    CHECK(sketch.sections[*first].id != sketch.sections[*second].id);
}
