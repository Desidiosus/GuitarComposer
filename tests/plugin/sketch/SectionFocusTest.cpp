// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/SectionFocus.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

using guitarcomposer::sketch::ChangedSection;
using guitarcomposer::sketch::newSectionId;
using guitarcomposer::sketch::Section;
using guitarcomposer::sketch::SectionId;
using guitarcomposer::sketch::Sketch;

Sketch sketchOf(const std::vector<std::string>& names)
{
    Sketch sketch{.sections = {}};
    for (const auto& name : names)
    {
        sketch.sections.push_back(Section{.name = name});
    }
    return sketch;
}

SectionId idAt(const Sketch& sketch, const std::size_t index)
{
    return sketch.sections[index].id;
}

ChangedSection removedAt(const std::size_t index)
{
    return {.id = newSectionId(), .index = index};
}

} // namespace

TEST_CASE("an undo inside a section opens that section", "[section-focus]")
{
    const auto sketch = sketchOf({"Intro", "Verse", "Chorus"});
    const ChangedSection changed{.id = idAt(sketch, 2), .index = 2};

    CHECK(openAfterHistory(sketch, idAt(sketch, 0), changed) == idAt(sketch, 2));
}

TEST_CASE("an undo that changes no section leaves the open tab", "[section-focus]")
{
    const auto sketch = sketchOf({"Intro", "Verse"});

    CHECK(openAfterHistory(sketch, idAt(sketch, 1), std::nullopt) == idAt(sketch, 1));
}

TEST_CASE("undoing an add opens the tab before it", "[section-focus]")
{
    const auto sketch = sketchOf({"Intro", "Verse"});

    CHECK(openAfterHistory(sketch, newSectionId(), removedAt(2)) == idAt(sketch, 1));
}

TEST_CASE("redoing a delete of the first section opens the new first tab", "[section-focus]")
{
    const auto sketch = sketchOf({"Chorus"});

    CHECK(openAfterHistory(sketch, idAt(sketch, 0), removedAt(0)) == idAt(sketch, 0));
}

TEST_CASE("deleting a tab opens the tab to its left", "[section-focus]")
{
    const auto sketch = sketchOf({"Intro", "Chorus"});

    CHECK(leftOfRemoved(sketch, 1) == idAt(sketch, 0));
    CHECK(leftOfRemoved(sketch, 2) == idAt(sketch, 1));
}

TEST_CASE("deleting the first tab opens the new first tab", "[section-focus]")
{
    const auto sketch = sketchOf({"Verse", "Chorus"});

    CHECK(leftOfRemoved(sketch, 0) == idAt(sketch, 0));
}

TEST_CASE("the open section stays open while it exists", "[section-focus]")
{
    const auto sketch = sketchOf({"Intro", "Verse"});

    CHECK(stillOpen(sketch, idAt(sketch, 1)) == idAt(sketch, 1));
}

TEST_CASE("a missing open section falls back to the first", "[section-focus]")
{
    const auto sketch = sketchOf({"Intro", "Verse"});

    CHECK(stillOpen(sketch, newSectionId()) == idAt(sketch, 0));
}
