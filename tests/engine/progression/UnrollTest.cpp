// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Unroll.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

TEST_CASE("unrolled chords follow each other from the section start", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 2.0), slot("G", 2.0)}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords == std::vector<UnrolledChord>{
                                 {.startBeats = 0.0, .lengthBeats = 4.0, .chord = chordNamed("Em")},
                                 {.startBeats = 4.0, .lengthBeats = 2.0, .chord = chordNamed("C"), .slotIndex = 1},
                                 {.startBeats = 6.0, .lengthBeats = 2.0, .chord = chordNamed("G"), .slotIndex = 2},
                             });
    CHECK(unrolled.lengthBeats == 8.0);
}

TEST_CASE("rests take time but play nothing", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), noChord(4.0), slot("G", 4.0), noChord(2.0)}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords == std::vector<UnrolledChord>{
                                 {.startBeats = 0.0, .lengthBeats = 4.0, .chord = chordNamed("Em")},
                                 {.startBeats = 8.0, .lengthBeats = 4.0, .chord = chordNamed("G"), .slotIndex = 2},
                             });
    CHECK(unrolled.lengthBeats == 14.0);
}

TEST_CASE("an unrolled section is counted in its own meter or the song's", "[unroll]")
{
    const theory::Meter sixEight{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};
    const Section ownMeter{.meter = sixEight, .slots = {slot("Em", 3.0)}};
    const Section songMeter{.slots = {slot("Em", 3.0)}};

    CHECK(unrollSection(ownMeter, threeFour).meter == sixEight);
    CHECK(unrollSection(songMeter, threeFour).meter == threeFour);
}

TEST_CASE("a repeat plays its body on every pass", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 2.0), slot("G", 2.0), slot("D", 4.0)},
                          .repeat = Repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = 3}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords ==
          std::vector<UnrolledChord>{
              {.startBeats = 0.0, .lengthBeats = 4.0, .chord = chordNamed("Em"), .slotIndex = 0, .pass = 1},
              {.startBeats = 4.0, .lengthBeats = 2.0, .chord = chordNamed("C"), .slotIndex = 1, .pass = 1},
              {.startBeats = 6.0, .lengthBeats = 2.0, .chord = chordNamed("G"), .slotIndex = 2, .pass = 1},
              {.startBeats = 8.0, .lengthBeats = 2.0, .chord = chordNamed("C"), .slotIndex = 1, .pass = 2},
              {.startBeats = 10.0, .lengthBeats = 2.0, .chord = chordNamed("G"), .slotIndex = 2, .pass = 2},
              {.startBeats = 12.0, .lengthBeats = 2.0, .chord = chordNamed("C"), .slotIndex = 1, .pass = 3},
              {.startBeats = 14.0, .lengthBeats = 2.0, .chord = chordNamed("G"), .slotIndex = 2, .pass = 3},
              {.startBeats = 16.0, .lengthBeats = 4.0, .chord = chordNamed("D"), .slotIndex = 3, .pass = 1},
          });
    CHECK(unrolled.lengthBeats == 20.0);
}

TEST_CASE("the last pass skips the first ending", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 4.0), slot("D", 4.0)},
                          .repeat = Repeat{.passCount = 3, .firstEndingSlotCount = 1}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords ==
          std::vector<UnrolledChord>{
              {.startBeats = 0.0, .lengthBeats = 4.0, .chord = chordNamed("Em"), .slotIndex = 0, .pass = 1},
              {.startBeats = 4.0, .lengthBeats = 4.0, .chord = chordNamed("C"), .slotIndex = 1, .pass = 1},
              {.startBeats = 8.0, .lengthBeats = 4.0, .chord = chordNamed("Em"), .slotIndex = 0, .pass = 2},
              {.startBeats = 12.0, .lengthBeats = 4.0, .chord = chordNamed("C"), .slotIndex = 1, .pass = 2},
              {.startBeats = 16.0, .lengthBeats = 4.0, .chord = chordNamed("Em"), .slotIndex = 0, .pass = 3},
              {.startBeats = 20.0, .lengthBeats = 4.0, .chord = chordNamed("D"), .slotIndex = 2, .pass = 1},
          });
    CHECK(unrolled.lengthBeats == 24.0);
}

TEST_CASE("a repeat with endings at the section's end stops after the body", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 4.0)},
                          .repeat = Repeat{.passCount = 2, .firstEndingSlotCount = 1}};

    const auto unrolled = unrollSection(section, kCommonTime);

    CHECK(unrolled.chords ==
          std::vector<UnrolledChord>{
              {.startBeats = 0.0, .lengthBeats = 4.0, .chord = chordNamed("Em"), .slotIndex = 0, .pass = 1},
              {.startBeats = 4.0, .lengthBeats = 4.0, .chord = chordNamed("C"), .slotIndex = 1, .pass = 1},
              {.startBeats = 8.0, .lengthBeats = 4.0, .chord = chordNamed("Em"), .slotIndex = 0, .pass = 2},
          });
    CHECK(unrolled.lengthBeats == 12.0);
}

TEST_CASE("a played beat without a repeat is its written beat", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 4.0)}};

    CHECK(writtenBeatAt(section, 6.0) == 6.0);
}

TEST_CASE("every pass of a repeat maps onto its slots", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 4.0)},
                          .repeat = Repeat{.bodySlotCount = 2, .passCount = 2}};

    CHECK(writtenBeatAt(section, 9.0) == 1.0);
    CHECK(writtenBeatAt(section, 13.0) == 5.0);
}

TEST_CASE("the last pass maps past the first ending", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), slot("C", 4.0), slot("D", 4.0)},
                          .repeat = Repeat{.passCount = 2, .firstEndingSlotCount = 1}};

    CHECK(writtenBeatAt(section, 5.0) == 5.0);
    CHECK(writtenBeatAt(section, 9.0) == 1.0);
    CHECK(writtenBeatAt(section, 13.0) == 9.0);
}

TEST_CASE("a played beat past the end maps to the section's end", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0)}};

    CHECK(writtenBeatAt(section, 10.0) == 4.0);
}

TEST_CASE("rests map onto their written slots", "[unroll]")
{
    const Section section{.slots = {slot("Em", 4.0), noChord(4.0)}, .repeat = Repeat{.bodySlotCount = 2}};

    CHECK(writtenBeatAt(section, 13.0) == 5.0);
}
