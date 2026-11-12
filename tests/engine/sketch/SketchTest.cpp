// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Sketch.h"

#include "SketchTestData.h"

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
    return {.scale = key(theory::Letter::E, theory::kNatural, "aeolian"), .sections = std::move(sections)};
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

TEST_CASE("a new sketch has no scale and one unlabelled empty section", "[sketch]")
{
    const Sketch sketch;

    CHECK_FALSE(sketch.scale.has_value());
    REQUIRE(sketch.sections.size() == 1);
    CHECK(sketch.sections.front() == Section{});
}

TEST_CASE("duplicating in a full sketch changes nothing", "[sketch]")
{
    auto sketch = sketchOf(std::vector(kMaxSections, Section{.name = "Verse"}));
    const auto original = sketch;

    CHECK(isFull(sketch));
    CHECK_FALSE(duplicateSection(sketch, 0).has_value());
    CHECK(sketch == original);
}
