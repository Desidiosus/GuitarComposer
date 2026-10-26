// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Unroll.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

TEST_CASE("unrolled chords follow each other from the section start", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 2.0), slot("G", 2.0)}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords == std::vector<TimedChord>{
                                 {.startBeats = 0.0, .lengthBeats = 4.0, .chord = sketchChord("Em")},
                                 {.startBeats = 4.0, .lengthBeats = 2.0, .chord = sketchChord("C")},
                                 {.startBeats = 6.0, .lengthBeats = 2.0, .chord = sketchChord("G")},
                             });
    CHECK(unrolled.lengthBeats == 8.0);
}

TEST_CASE("rests take time but play nothing", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), noChord(4.0), slot("G", 4.0), noChord(2.0)}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords == std::vector<TimedChord>{
                                 {.startBeats = 0.0, .lengthBeats = 4.0, .chord = sketchChord("Em")},
                                 {.startBeats = 8.0, .lengthBeats = 4.0, .chord = sketchChord("G")},
                             });
    CHECK(unrolled.lengthBeats == 14.0);
}

TEST_CASE("an unrolled section is counted in its own meter or the song's", "[unroll]")
{
    const analysis::Meter sixEight{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};
    const analysis::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};
    const Section ownMeter{.meter = sixEight, .slots = {slot("Em", 3.0)}};
    const Section songMeter{.slots = {slot("Em", 3.0)}};

    CHECK(unrollSection(ownMeter, threeFour).meter == sixEight);
    CHECK(unrollSection(songMeter, threeFour).meter == threeFour);
}
