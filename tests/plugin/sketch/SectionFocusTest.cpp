// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/SectionFocus.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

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

} // namespace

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

    CHECK(stillOpen(sketch, guitarcomposer::sketch::newSectionId()) == idAt(sketch, 0));
}
