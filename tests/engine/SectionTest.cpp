// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Section.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr double kCommonTimeBar = 4.0;

} // namespace

TEST_CASE("a new chord lasts one bar of the song meter", "[sketch]")
{
    Section section;

    insertChord(section, 0, sketchChord("Em"), kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar)});
}

TEST_CASE("a section's own meter sets the length of a new chord", "[sketch]")
{
    Section section{.meter =
                        analysis::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};

    insertChord(section, 0, sketchChord("Em"), kCommonTime);

    CHECK(section.slots.front().lengthBeats == 3.0);
}

TEST_CASE("a new chord lasts one bar of the meter where it starts", "[sketch]")
{
    const analysis::Meter meter{.changes = {{.startBeats = 4.0, .numerator = 3, .denominator = 4}}};
    Section section{.slots = {slot("Em", 4.0)}};

    insertChord(section, 1, sketchChord("C"), meter);

    CHECK(section.slots.back() == slot("C", 3.0));
}

TEST_CASE("an inserted rest pushes later chords back by one bar", "[sketch]")
{
    Section section{.slots = {slot("Em", 4.0), slot("G", 2.0)}};

    insertNoChord(section, 1, kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", 4.0), noChord(kCommonTimeBar), slot("G", 2.0)});
    CHECK(section.startBeatsOf(2) == 8.0);
    CHECK(section.lengthBeats() == 10.0);
}

TEST_CASE("deleting a chord closes the gap", "[sketch]")
{
    Section section{.slots = {slot("Em", 4.0), noChord(4.0), slot("G", 2.0)}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(4.0), slot("G", 2.0)});
    CHECK(section.startBeatsOf(1) == 4.0);
}

TEST_CASE("moving a chord later shifts the chords it passes back", "[sketch]")
{
    Section section{.slots = {slot("Em", 4.0), slot("C", 2.0), slot("G", 2.0), slot("D", 4.0)}};

    moveSlot(section, 0, 2);

    CHECK(section.slots == std::vector{slot("C", 2.0), slot("G", 2.0), slot("Em", 4.0), slot("D", 4.0)});
}

TEST_CASE("moving a chord earlier shifts the chords it passes forward", "[sketch]")
{
    Section section{.slots = {slot("Em", 4.0), slot("C", 2.0), slot("G", 2.0), slot("D", 4.0)}};

    moveSlot(section, 3, 0);

    CHECK(section.slots == std::vector{slot("D", 4.0), slot("Em", 4.0), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("moving a chord to its own place changes nothing", "[sketch]")
{
    const Section original{.slots = {slot("Em", 4.0), slot("C", 2.0)}};
    Section section = original;

    moveSlot(section, 1, 1);

    CHECK(section == original);
}
