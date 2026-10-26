// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Section.h"

#include "SketchTestData.h"
#include "engine/analysis/Beats.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <limits>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr double kCommonTimeBar = 4.0;
constexpr double kQuarterNote = 1.0;
constexpr double kEighthNote = 0.5;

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

TEST_CASE("resizing snaps the chord's end to the grid", "[sketch]")
{
    Section section{.slots = {slot("Em", 4.0), slot("G", 4.0)}};

    resizeSlot(section, 0, 2.3, kEighthNote);

    CHECK(section.slots.front().lengthBeats == 2.5);
    CHECK(section.startBeatsOf(1) == 2.5);
}

TEST_CASE("a resized chord keeps at least one grid step", "[sketch]")
{
    Section section{.slots = {slot("Em", 4.0)}};

    resizeSlot(section, 0, 0.1, kQuarterNote);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);

    resizeSlot(section, 0, -3.0, kQuarterNote);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);
}

TEST_CASE("grid lines count from the section start", "[sketch]")
{
    Section section{.slots = {slot("Em", 1.5), slot("G", 4.0)}};

    resizeSlot(section, 1, 2.2, kQuarterNote);
    CHECK(section.slots.back().lengthBeats == 2.5);

    resizeSlot(section, 1, 0.1, kQuarterNote);
    CHECK(section.slots.back().lengthBeats == 1.5);
}

TEST_CASE("a chord starting just before a grid line keeps one grid step", "[sketch]")
{
    constexpr double kSixteenthNote = 0.25;
    constexpr double kOneTick = 1.0 / 960.0;
    Section section{.slots = {slot("Em", kCommonTimeBar - kOneTick), slot("G", kCommonTimeBar)}};

    resizeSlot(section, 1, 0.0, kSixteenthNote);

    CHECK(section.slots.back().lengthBeats >= kSixteenthNote);
    CHECK_THAT(section.lengthBeats(),
               Catch::Matchers::WithinAbs(kCommonTimeBar + kSixteenthNote, analysis::kBeatTolerance));
}

TEST_CASE("an end halfway between grid lines snaps to the later line", "[sketch]")
{
    constexpr double kEighthTriplet = 1.0 / 3.0;
    constexpr double kOneAndAHalfSteps = 1.5 * kEighthTriplet;
    Section section{.slots = {slot("Em", kEighthTriplet), slot("C", kEighthTriplet), slot("G", 4.0)}};

    resizeSlot(section, 2, kOneAndAHalfSteps, kEighthTriplet);

    CHECK_THAT(section.slots.back().lengthBeats,
               Catch::Matchers::WithinAbs(2 * kEighthTriplet, analysis::kBeatTolerance));
}

TEST_CASE("a resize without a finite length or grid step changes nothing", "[sketch]")
{
    const Section original{.slots = {slot("Em", 4.0), slot("G", 4.0)}};
    Section section = original;

    resizeSlot(section, 0, std::numeric_limits<double>::quiet_NaN(), kQuarterNote);
    resizeSlot(section, 0, std::numeric_limits<double>::infinity(), kQuarterNote);
    resizeSlot(section, 0, 2.0, 0.0);
    resizeSlot(section, 0, 2.0, -kQuarterNote);
    resizeSlot(section, 0, 2.0, std::numeric_limits<double>::quiet_NaN());

    CHECK(section == original);
}

TEST_CASE("triplet grid lines stay reachable after several chords", "[sketch]")
{
    constexpr double kEighthTriplet = 1.0 / 3.0;
    constexpr std::size_t kTripletChords = 7;
    Section section{.slots = std::vector(kTripletChords, slot("Em", kEighthTriplet))};
    section.slots.push_back(slot("G", 4.0));

    resizeSlot(section, kTripletChords, 0.0, kEighthTriplet);

    CHECK_THAT(section.slots.back().lengthBeats,
               Catch::Matchers::WithinAbs(kEighthTriplet, analysis::kBeatTolerance));
}

TEST_CASE("slot edits at a missing index change nothing", "[sketch]")
{
    const Section original{.slots = {slot("Em", 4.0), slot("G", 4.0)}};
    Section section = original;

    insertChord(section, 3, sketchChord("C"), kCommonTime);
    insertNoChord(section, 3, kCommonTime);
    deleteSlot(section, 2);
    moveSlot(section, 2, 0);
    moveSlot(section, 0, 2);
    resizeSlot(section, 2, kQuarterNote, kQuarterNote);

    CHECK(section == original);
}

TEST_CASE("the start past the last slot is the section length", "[sketch]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("G", 2.0)}};

    CHECK(section.startBeatsOf(5) == section.lengthBeats());
}
