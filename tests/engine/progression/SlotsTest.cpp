// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"

#include "SessionTestData.h"
#include "engine/theory/time/Beats.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;
constexpr double kEighthNote = 0.5;
constexpr double kSixteenthNote = 0.25;
constexpr double kHalfBar = 2.0;
constexpr std::array<std::size_t, 1> kFirstChord{0};
const theory::Meter kEightFour{.changes = {{.numerator = 8}}};

Section unevenChords()
{
    return {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar),
                      slot("D", kCommonTimeBarBeats)}};
}

Section fullWithChordInOnlyEndingSlot()
{
    Section section{.slots = std::vector(kBarsInFullSection, noChord(kCommonTimeBarBeats))};
    section.slots[1] = slot("Em", kCommonTimeBarBeats);
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1};
    return section;
}

} // namespace

TEST_CASE("a new chord lasts one bar of the song meter", "[slots]")
{
    Section section;

    insertChord(section, 0, chordNamed("Em"), kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a section's own meter sets the length of a new chord", "[slots]")
{
    Section section{.meter = theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};

    insertChord(section, 0, chordNamed("Em"), kCommonTime);

    CHECK(section.slots.front().lengthBeats == 3.0);
}

TEST_CASE("a new chord lasts one bar of the meter where it starts", "[slots]")
{
    const theory::Meter meter{.changes = {{.startBeats = 4.0, .numerator = 3, .denominator = 4}}};
    Section section{.slots = {slot("Em", kCommonTimeBarBeats)}};

    insertChord(section, 1, chordNamed("C"), meter);

    CHECK(section.slots.back() == slot("C", 3.0));
}

TEST_CASE("an inserted rest pushes later chords back by one bar", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", 2.0)}};

    insertRest(section, 1, kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(section.startBeatsOf(2) == 8.0);
    CHECK(section.lengthBeats() == 10.0);
}

TEST_CASE("deleting a chord closes the gap", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", 2.0)}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(section.startBeatsOf(1) == 4.0);
}

TEST_CASE("moving a chord later shifts the chords it passes back", "[slots]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0), slot("D", kCommonTimeBarBeats)}};

    moveSlot(section, 0, 2, kCommonTime);

    CHECK(section.slots ==
          std::vector{slot("C", 2.0), slot("G", 2.0), slot("Em", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("moving a chord earlier shifts the chords it passes forward", "[slots]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0), slot("D", kCommonTimeBarBeats)}};

    moveSlot(section, 3, 0, kCommonTime);

    CHECK(section.slots ==
          std::vector{slot("D", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("moving a chord to its own place changes nothing", "[slots]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0)}};
    Section section = original;

    moveSlot(section, 1, 1, kCommonTime);

    CHECK(section == original);
}

TEST_CASE("a copied chord keeps its length and leaves the original", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0)}};

    CHECK(copySlot(section, 1, 0, kCommonTime));

    CHECK(section.slots ==
          std::vector{slot("C", 2.0), slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("a chord can be copied after the last one", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0)}};

    CHECK(copySlot(section, 0, 2, kCommonTime));

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a copy into a full section changes nothing", "[slots]")
{
    const auto original = oneBarChords(kBarsInFullSection);
    Section section = original;

    CHECK_FALSE(copySlot(section, 0, 1, kCommonTime));

    CHECK(section == original);
}

TEST_CASE("a copy inside a repeat body makes the body longer", "[slots]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 2};

    copySlot(section, 2, 1, kCommonTime);

    CHECK(section.repeat->bodySlotCount == 3);
}

TEST_CASE("a chord moved onto a later one replaces it and closes its old slot", "[slots]")
{
    auto section = unevenChords();

    CHECK(moveSlotOnto(section, 0, 2) == 1);

    CHECK(section.slots == std::vector{slot("C", kHalfBar), slot("Em", kHalfBar), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a chord moved onto an earlier one replaces it and closes its old slot", "[slots]")
{
    auto section = unevenChords();

    CHECK(moveSlotOnto(section, 3, 1) == 1);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("D", kHalfBar), slot("G", kHalfBar)});
}

TEST_CASE("a chord moved onto a rest fills it", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{slot("Em", kHalfBar)});
}

TEST_CASE("a rest moved onto a chord replaces it with a rest", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 1, 0) == 0);

    CHECK(section.slots == std::vector{noChord(kCommonTimeBarBeats)});
}

TEST_CASE("a rest moved onto a rest leaves one rest", "[slots]")
{
    Section section{.slots = {noChord(kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{noChord(kHalfBar)});
}

TEST_CASE("an ending's only chord moved onto another leaves a rest", "[slots]")
{
    const auto original = fullWithChordInOnlyEndingSlot();
    auto section = original;

    CHECK(moveSlotOnto(section, 1, 2) == 2);

    CHECK(section.slots.size() == original.slots.size());
    CHECK(section.slots[1] == noChord(kCommonTimeBarBeats));
    CHECK(section.slots[2] == slot("Em", kCommonTimeBarBeats));
    CHECK(section.repeat == original.repeat);
}

TEST_CASE("moving the only chord of a repeat onto another removes the repeat", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}};
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = 2};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a chord copied onto another keeps the slot's length", "[slots]")
{
    auto section = unevenChords();

    CHECK(copySlotOnto(section, 0, 1));

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("Em", kHalfBar), slot("G", kHalfBar),
                                       slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a copy can replace a chord in a full section", "[slots]")
{
    auto section = fullSection();
    section.slots[0] = slot("Em", kCommonTimeBarBeats);

    CHECK(copySlotOnto(section, 0, 1));

    CHECK(section.slots.size() == kQuarterNotesInFullSection);
    CHECK(section.slots[1] == slot("Em", kQuarterNote));
}

TEST_CASE("a chord dropped on itself or past the end changes nothing", "[slots]")
{
    const auto original = unevenChords();
    auto section = original;
    const auto pastEnd = original.slots.size();

    CHECK_FALSE(moveSlotOnto(section, 1, 1));
    CHECK_FALSE(moveSlotOnto(section, pastEnd, 1));
    CHECK_FALSE(moveSlotOnto(section, 1, pastEnd));
    CHECK_FALSE(copySlotOnto(section, 1, 1));
    CHECK_FALSE(copySlotOnto(section, pastEnd, 1));
    CHECK_FALSE(copySlotOnto(section, 1, pastEnd));

    CHECK(section == original);
}

TEST_CASE("resizing snaps the chord's end to the grid", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};

    resizeSlots(section, kFirstChord, 0, 2.3, kEighthNote, kCommonTime);

    CHECK(section.slots.front().lengthBeats == 2.5);
    CHECK(section.startBeatsOf(1) == 2.5);
}

TEST_CASE("a resized chord keeps at least one grid step", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats)}};

    resizeSlots(section, kFirstChord, 0, 0.1, kQuarterNote, kCommonTime);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);

    resizeSlots(section, kFirstChord, 0, -3.0, kQuarterNote, kCommonTime);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);
}

TEST_CASE("grid lines count from the section start", "[slots]")
{
    Section section{.slots = {slot("Em", 1.5), slot("G", kCommonTimeBarBeats)}};

    resizeSlots(section, std::vector<std::size_t>{1}, 1, 3.7, kQuarterNote, kCommonTime);
    CHECK(section.slots.back().lengthBeats == 2.5);

    resizeSlots(section, std::vector<std::size_t>{1}, 1, 1.6, kQuarterNote, kCommonTime);
    CHECK(section.slots.back().lengthBeats == 1.5);
}

TEST_CASE("a chord starting just before a grid line keeps one grid step", "[slots]")
{
    constexpr double kOneTick = 1.0 / 960.0;
    Section section{.slots = {slot("Em", kCommonTimeBarBeats - kOneTick), slot("G", kCommonTimeBarBeats)}};

    resizeSlots(section, std::vector<std::size_t>{1}, 1, kCommonTimeBarBeats - kOneTick, kSixteenthNote, kCommonTime);

    CHECK(section.slots.back().lengthBeats >= kSixteenthNote);
    CHECK_THAT(section.lengthBeats(),
               Catch::Matchers::WithinAbs(kCommonTimeBarBeats + kSixteenthNote, theory::kBeatTolerance));
}

TEST_CASE("an end halfway between grid lines snaps to the later line", "[slots]")
{
    constexpr double kEighthTriplet = 1.0 / 3.0;
    constexpr double kOneAndAHalfSteps = 1.5 * kEighthTriplet;
    Section section{.slots = {slot("Em", kEighthTriplet), slot("C", kEighthTriplet), slot("G", kCommonTimeBarBeats)}};

    resizeSlots(section, std::vector<std::size_t>{2}, 2, 2 * kEighthTriplet + kOneAndAHalfSteps, kEighthTriplet,
                kCommonTime);

    CHECK_THAT(section.slots.back().lengthBeats,
               Catch::Matchers::WithinAbs(2 * kEighthTriplet, theory::kBeatTolerance));
}

TEST_CASE("a resize without a finite end or grid step changes nothing", "[slots]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    Section section = original;

    resizeSlots(section, kFirstChord, 0, std::numeric_limits<double>::quiet_NaN(), kQuarterNote, kCommonTime);
    resizeSlots(section, kFirstChord, 0, std::numeric_limits<double>::infinity(), kQuarterNote, kCommonTime);
    resizeSlots(section, kFirstChord, 0, 2.0, 0.0, kCommonTime);
    resizeSlots(section, kFirstChord, 0, 2.0, -kQuarterNote, kCommonTime);
    resizeSlots(section, kFirstChord, 0, 2.0, std::numeric_limits<double>::quiet_NaN(), kCommonTime);

    CHECK(section == original);
}

TEST_CASE("triplet grid lines can still be snapped to after several chords", "[slots]")
{
    constexpr double kEighthTriplet = 1.0 / 3.0;
    constexpr std::size_t kTripletChords = 7;
    Section section{.slots = std::vector(kTripletChords, slot("Em", kEighthTriplet))};
    section.slots.push_back(slot("G", kCommonTimeBarBeats));

    resizeSlots(section, std::vector<std::size_t>{kTripletChords}, kTripletChords, kTripletChords * kEighthTriplet,
                kEighthTriplet, kCommonTime);

    CHECK_THAT(section.slots.back().lengthBeats, Catch::Matchers::WithinAbs(kEighthTriplet, theory::kBeatTolerance));
}

TEST_CASE("moving a chord's start hands the time to the chord before", "[slots]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}};

    moveSlotStart(section, 1, 5.3, kEighthNote);

    CHECK(section.slots == std::vector{slot("Em", 5.5), slot("G", 2.5), slot("C", kCommonTimeBarBeats)});
}

TEST_CASE("a moved start leaves both chords at least one grid step", "[slots]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};

    moveSlotStart(section, 1, 20.0, kQuarterNote);
    CHECK(section.slots == std::vector{slot("Em", 7.0), slot("G", kQuarterNote)});

    moveSlotStart(section, 1, -3.0, kQuarterNote);
    CHECK(section.slots == std::vector{slot("Em", kQuarterNote), slot("G", 7.0)});
}

TEST_CASE("a chord's start moved left never ends up further right", "[slots]")
{
    const Section original{.slots = {slot("Em", kSixteenthNote), slot("G", kCommonTimeBarBeats)}};
    auto section = original;

    moveSlotStart(section, 1, -1.0, kQuarterNote);

    CHECK(section == original);
}

TEST_CASE("a chord's start moved right never ends up further left", "[slots]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kSixteenthNote)}};
    auto section = original;

    moveSlotStart(section, 1, 6.0, kQuarterNote);

    CHECK(section == original);
}

TEST_CASE("a moved start keeps the earlier chord at most 256 beats long", "[slots]")
{
    Section section{.slots = {slot("Em", kMaxSlotBeats - kCommonTimeBarBeats), slot("G", kTwoBars)}};

    moveSlotStart(section, 1, kMaxSlotBeats + kTwoBars, kQuarterNote);

    CHECK(section.slots == std::vector{slot("Em", kMaxSlotBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("the first chord's start stays put", "[slots]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    Section section = original;

    moveSlotStart(section, 0, 2.0, kQuarterNote);
    moveSlotStart(section, 1, std::numeric_limits<double>::quiet_NaN(), kQuarterNote);
    moveSlotStart(section, 1, 2.0, 0.0);

    CHECK(section == original);
}

TEST_CASE("slot edits at a missing index change nothing", "[slots]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    Section section = original;

    insertChord(section, 3, chordNamed("C"), kCommonTime);
    insertRest(section, 3, kCommonTime);
    deleteSlot(section, 2);
    moveSlot(section, 2, 0, kCommonTime);
    moveSlot(section, 0, 2, kCommonTime);
    resizeSlots(section, std::vector<std::size_t>{2}, 2, kQuarterNote, kQuarterNote, kCommonTime);
    resizeSlots(section, std::vector<std::size_t>{0, 2}, 2, kQuarterNote, kQuarterNote, kCommonTime);
    moveSlotStart(section, 2, kQuarterNote, kQuarterNote);

    CHECK(section == original);
}

TEST_CASE("deleting a chord in the repeat shortens it", "[slots]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    deleteSlot(section, 1);

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("deleting a chord before the repeat moves it up", "[slots]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};

    deleteSlot(section, 0);

    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 1});
}

TEST_CASE("deleting the only chord of a repeat without endings removes it", "[slots]")
{
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)}, .repeat = Repeat{}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{slot("D", kCommonTimeBarBeats)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("deleting the only chord of an ending leaves a rest", "[slots]")
{
    const Repeat repeat{.firstEndingSlotCount = 1};
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", 2.0)}, .repeat = repeat};

    deleteSlot(section, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), noChord(2.0)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("deleting the only chord of a body with endings leaves a rest", "[slots]")
{
    const Repeat repeat{.firstEndingSlotCount = 1};
    Section section{.slots = {slot("C", 2.0), slot("G", kCommonTimeBarBeats)}, .repeat = repeat};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(2.0), slot("G", kCommonTimeBarBeats)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("deleting the rest left in the first ending removes the endings", "[slots]")
{
    Section section{
        .slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.firstEndingSlotCount = 1}};

    deleteSlot(section, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{});
}

TEST_CASE("deleting the rest left in the body removes the repeat", "[slots]")
{
    Section section{.slots = {noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
                    .repeat = Repeat{.firstEndingSlotCount = 1}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{slot("D", kCommonTimeBarBeats)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a chord inserted at the start sign joins the segment it is given", "[slots]")
{
    const Section original{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};
    Section before = original;
    Section inside = original;

    insertChord(before, 1, chordNamed("Am"), kCommonTime, SegmentSource::PreviousSlot);
    insertChord(inside, 1, chordNamed("Am"), kCommonTime, SegmentSource::NextSlot);

    CHECK(before.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
}

TEST_CASE("a chord inserted at the end sign joins the segment it is given", "[slots]")
{
    const Section original{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};
    Section inside = original;
    Section after = original;

    insertChord(inside, 2, chordNamed("Am"), kCommonTime, SegmentSource::PreviousSlot);
    insertChord(after, 2, chordNamed("Am"), kCommonTime, SegmentSource::NextSlot);

    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
    CHECK(after.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a rest inserted after the first ending joins the segment it is given", "[slots]")
{
    const Section original{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.firstEndingSlotCount = 1}};
    Section first = original;
    Section second = original;

    insertRest(first, 2, kCommonTime, SegmentSource::PreviousSlot);
    insertRest(second, 2, kCommonTime, SegmentSource::NextSlot);

    CHECK(first.repeat == Repeat{.firstEndingSlotCount = 2});
    CHECK(second.repeat == Repeat{.firstEndingSlotCount = 1});
}

TEST_CASE("moving a chord out of the repeat shortens it", "[slots]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    moveSlot(section, 1, 3, kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("D", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("moving a chord into the repeat grows it", "[slots]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    moveSlot(section, 0, 1, kCommonTime);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
}

TEST_CASE("moving the only chord of an ending leaves a rest", "[slots]")
{
    const Repeat repeat{.firstEndingSlotCount = 1};
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", 2.0), slot("D", kCommonTimeBarBeats),
                              slot("B7", kCommonTimeBarBeats)},
                    .repeat = repeat};

    CHECK(moveSlot(section, 1, 4, kCommonTime));
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), noChord(2.0), slot("D", kCommonTimeBarBeats),
                                       slot("B7", kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("dropping a chord on its own place keeps the repeat", "[slots]")
{
    const Section loneBody{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                           .repeat = Repeat{.firstEndingSlotCount = 1}};
    const Section twoChordBody{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                               .repeat = Repeat{.bodySlotCount = 2}};
    Section first = loneBody;
    Section second = twoChordBody;

    moveSlot(first, 0, 0, kCommonTime);
    moveSlot(second, 1, 1, kCommonTime, SegmentSource::PreviousSlot);

    CHECK(first == loneBody);
    CHECK(second == twoChordBody);
}

TEST_CASE("dropping the only slot of a body or ending on its own place keeps it", "[slots]")
{
    const Section loneBody{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                           .repeat = Repeat{}};
    const Section restEnding{
        .slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.firstEndingSlotCount = 1}};
    Section body = loneBody;
    Section rest = restEnding;

    moveSlot(body, 0, 0, kCommonTime);
    moveSlot(rest, 1, 1, kCommonTime, SegmentSource::PreviousSlot);

    CHECK(body == loneBody);
    CHECK(rest == restEnding);
}

TEST_CASE("the only chord of a body or ending dropped just before it leaves a rest", "[slots]")
{
    Section loneBody = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    Section loneEnding = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});

    CHECK(moveSlot(loneBody, 1, 1, kCommonTime, SegmentSource::PreviousSlot));
    CHECK(moveSlot(loneEnding, 2, 2, kCommonTime, SegmentSource::PreviousSlot));

    CHECK(loneBody.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                        noChord(kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                        slot("D", kCommonTimeBarBeats)});
    CHECK(loneBody.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    CHECK(loneEnding.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                          slot("G", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats),
                                          slot("D", kCommonTimeBarBeats)});
    CHECK(loneEnding.repeat == Repeat{.bodySlotCount = 3, .firstEndingSlotCount = 1});
}

TEST_CASE("an ending's only chord dropped right after itself stays put", "[slots]")
{
    const Section loneEnding = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    Section section = loneEnding;

    CHECK_FALSE(moveSlot(section, 2, 3, kCommonTime, SegmentSource::PreviousSlot));
    CHECK(section == loneEnding);
}

TEST_CASE("a body's only chord dropped right after itself stays put", "[slots]")
{
    const Section loneBody = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    Section section = loneBody;

    CHECK_FALSE(moveSlot(section, 1, 2, kCommonTime, SegmentSource::PreviousSlot));
    CHECK(section == loneBody);
}

TEST_CASE("dropping a chord past the end sign moves it out of the body", "[slots]")
{
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                    .repeat = Repeat{.bodySlotCount = 2}};

    moveSlot(section, 1, 1, kCommonTime, SegmentSource::NextSlot);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.bodySlotCount = 1});
}

TEST_CASE("inserting into a full section changes nothing", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection);
    const auto original = section;

    CHECK(isFull(section, kCommonTime));
    CHECK_FALSE(insertChord(section, 0, chordNamed("C"), kCommonTime));
    CHECK_FALSE(insertRest(section, 0, kCommonTime));
    CHECK(section == original);
}

TEST_CASE("an insert reports that it added a slot", "[slots]")
{
    Section section;

    CHECK(insertChord(section, 0, chordNamed("Em"), kCommonTime));
    CHECK(insertRest(section, 1, kCommonTime));
    CHECK(section.slots.size() == 2);
}

TEST_CASE("a move that would leave a rest in a full section changes nothing", "[slots]")
{
    auto section = fullWithChordInOnlyEndingSlot();
    const auto original = section;

    CHECK_FALSE(moveSlot(section, 1, 3, kCommonTime));
    CHECK(section == original);
}

TEST_CASE("a move that closes its slot works in a full section", "[slots]")
{
    auto section = fullWithChordInOnlyEndingSlot();

    CHECK(moveSlot(section, 2, 3, kCommonTime));
}

TEST_CASE("a resized chord is at most 256 beats long", "[slots]")
{
    auto section = fourChords();

    resizeSlots(section, std::vector<std::size_t>{1}, 1, kMaxSlotBeats + kTwoBars, kQuarterNote, kEightFour);

    CHECK(section.slots[1].lengthBeats == kMaxSlotBeats);
    CHECK(section.slots[2] == fourChords().slots[2]);
}

TEST_CASE("a chord at the length limit still ends on the grid", "[slots]")
{
    constexpr double kThreeFourBar = 3.0;
    constexpr double kEightyFiveBars = 85 * kThreeFourBar;
    Section section{.slots = {slot("Em", kThreeFourBar)}};

    resizeSlots(section, kFirstChord, 0, kMaxSlotBeats + kThreeFourBar, kThreeFourBar, kCommonTime);

    CHECK(section.slots.front().lengthBeats == kEightyFiveBars);
}

TEST_CASE("a new chord is at most 256 beats long", "[slots]")
{
    constexpr std::int32_t kLongBarNumerator = 65;
    const theory::Meter longBars{.changes = {{.numerator = kLongBarNumerator, .denominator = 1}}};
    Section section;

    CHECK(insertChord(section, 0, chordNamed("Em"), longBars));
    CHECK(section.slots.front().lengthBeats == kMaxSlotBeats);
}

TEST_CASE("a new chord is not inserted for a bar without length", "[slots]")
{
    const theory::Meter emptyBars{.changes = {{.numerator = 0}}};
    Section section;

    CHECK_FALSE(insertRest(section, 0, emptyBars));
    CHECK(section.slots.empty());
}

TEST_CASE("a chord without notes is not inserted", "[slots]")
{
    auto section = fourChords();

    CHECK_FALSE(insertChord(section, 0, progression::Chord{}, kCommonTime));
    CHECK(section == fourChords());
}

TEST_CASE("slot lengths a rounding error apart are equal", "[slots]")
{
    constexpr double kTenth = 0.1;
    constexpr double kFifth = 0.2;
    constexpr double kSum = 0.3;
    CHECK(noChord(kTenth + kFifth) == noChord(kSum));
    CHECK_FALSE(noChord(kSum) == noChord(kFifth));
}

namespace
{

constexpr double kDoubled = 2.0;
constexpr double kHalved = 0.5;
constexpr std::size_t kPastedCount = 2;
constexpr std::size_t kBodySlots = 2;
constexpr std::size_t kLastBodySlot = kBodySlots - 1;
constexpr std::size_t kFirstEndingSlot = 1;
constexpr std::size_t kRepeatEnd = 2;
constexpr std::size_t kFirstSlot = 0;
constexpr std::size_t kSecondSlot = 1;
constexpr std::size_t kSectionEnd = 4;
constexpr std::size_t kFirstDroppedAfterRemovingTwo = kSectionEnd - 2;

std::vector<ChordSlot> twoChords()
{
    return {slot("A", kCommonTimeBarBeats), slot("B", kCommonTimeBarBeats)};
}

Section sectionWithOneSlotFirstEnding()
{
    return withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1});
}

Section sectionWithTwoSlotFirstEnding()
{
    return withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 2});
}

} // namespace

TEST_CASE("deleting several chords closes every gap", "[slots]")
{
    auto section = fourChords();

    deleteSlots(section, std::vector<std::size_t>{0, 2});

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("deleting an ending's only chord among several leaves a rest", "[slots]")
{
    auto section = sectionWithOneSlotFirstEnding();

    deleteSlots(section, std::vector<std::size_t>{1, 2});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat->firstEndingSlotCount == 1);
}

TEST_CASE("cutting chords leaves rests of the same length", "[slots]")
{
    auto section = unevenChords();

    cutSlots(section, std::vector<std::size_t>{0, 1});

    CHECK(section.slots == std::vector{noChord(kCommonTimeBarBeats), noChord(kHalfBar), slot("G", kHalfBar),
                                       slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("cut chords at the end of the section are removed", "[slots]")
{
    auto section = fourChords();

    cutSlots(section, std::vector<std::size_t>{1, 3});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("a cut keeps a rest that was already at the end", "[slots]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}};

    cutSlots(section, std::vector<std::size_t>{1});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
}

TEST_CASE("a cut keeps the bars before an ending chord that stays a rest", "[slots]")
{
    auto section = withRepeat(
        {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}},
        {.startSlot = 0, .bodySlotCount = kBodySlots, .firstEndingSlotCount = 1});

    cutSlots(section, std::vector<std::size_t>{1, 2});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(section.repeat->bodySlotCount == kBodySlots);
}

TEST_CASE("cutting the last bar of a repeat leaves the repeat", "[slots]")
{
    const Repeat oneBarRepeat{.startSlot = 1, .bodySlotCount = 1, .passCount = 4};
    auto section =
        withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}}, oneBarRepeat);

    cutSlots(section, std::vector<std::size_t>{1});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(section.repeat == oneBarRepeat);
}

TEST_CASE("cutting a rest at the end of an ending keeps the ending", "[slots]")
{
    auto section = withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}},
                              {.startSlot = 0, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    const auto repeat = section.repeat;

    cutSlots(section, std::vector<std::size_t>{1});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("pasting after a repeat body's last chord joins the body", "[slots]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, kLastBodySlot, pasted, kCommonTime);

    CHECK(result.first == kBodySlots);
    CHECK(result.count == kPastedCount);
    CHECK(section.repeat->bodySlotCount == kBodySlots + kPastedCount);
}

TEST_CASE("pasting after a chord in the first ending joins the ending", "[slots]")
{
    auto section = sectionWithOneSlotFirstEnding();
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, kFirstEndingSlot, pasted, kCommonTime);

    CHECK(result.first == kFirstEndingSlot + 1);
    CHECK(section.repeat->firstEndingSlotCount == 1 + kPastedCount);
    CHECK(section.slots[kFirstEndingSlot + 1] == pasted[0]);
    CHECK(section.slots[kFirstEndingSlot + kPastedCount] == pasted[1]);
}

TEST_CASE("pasting with nothing selected goes after everything", "[slots]")
{
    auto section = sectionWithOneSlotFirstEnding();
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, std::nullopt, pasted, kCommonTime);

    CHECK(result.first == kSectionEnd);
    CHECK(section.slots.size() == kSectionEnd + kPastedCount);
    CHECK(section.slots[kSectionEnd] == pasted[0]);
    CHECK(section.slots[kSectionEnd + 1] == pasted[1]);
    CHECK(section.repeat == sectionWithOneSlotFirstEnding().repeat);
}

TEST_CASE("pasting into a full section pastes only what fits", "[slots]")
{
    auto section = fullSection();
    section.slots.pop_back();
    const std::vector pasted{slot("A", kQuarterNote), slot("B", kQuarterNote)};

    const auto result = pasteSlots(section, kFirstSlot, pasted, kCommonTime);

    CHECK(result.first == kSecondSlot);
    CHECK(result.count == 1);
    CHECK(section.slots[kSecondSlot] == pasted[0]);
    CHECK(isFull(section, kCommonTime));
}

TEST_CASE("doubling chords doubles each length", "[slots]")
{
    auto section = unevenChords();

    multiplySlotLengths(section, std::vector<std::size_t>{1, 2}, kDoubled);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("halving is refused below the shortest length", "[slots]")
{
    const auto section = unevenChords();
    const std::vector<std::size_t> indices{1};

    CHECK_FALSE(canMultiplySlotLengths(section, indices, kHalved, kHalfBar * 2, kCommonTime));
    CHECK(canMultiplySlotLengths(section, indices, kHalved, kHalfBar / 2, kCommonTime));
}

TEST_CASE("doubling is refused past the longest chord", "[slots]")
{
    const Section section{.slots = {slot("Em", kMaxSlotBeats), slot("C", kCommonTimeBarBeats)}};

    CHECK_FALSE(canMultiplySlotLengths(section, std::vector<std::size_t>{0}, kDoubled, kHalfBar, kEightFour));
    CHECK(canMultiplySlotLengths(section, std::vector<std::size_t>{1}, kDoubled, kHalfBar, kEightFour));
}

TEST_CASE("moving two chords to the end puts them side by side", "[slots]")
{
    auto section = fourChords();

    CHECK(moveSlots(section, std::vector<std::size_t>{0, 2}, kSectionEnd, kCommonTime) ==
          kFirstDroppedAfterRemovingTwo);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("moving chords to the start keeps their order", "[slots]")
{
    auto section = fourChords();

    CHECK(moveSlots(section, std::vector<std::size_t>{1, 3}, kFirstSlot, kCommonTime) == kFirstSlot);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("moving chords to where they already are changes nothing", "[slots]")
{
    const auto original = fourChords();
    auto section = original;

    CHECK(moveSlots(section, std::vector<std::size_t>{1, 2}, 2, kCommonTime) == std::nullopt);

    CHECK(section == original);
}

TEST_CASE("moving ending chords to where they already are changes nothing", "[slots]")
{
    const auto original = sectionWithTwoSlotFirstEnding();
    const std::vector<std::size_t> endingChords{1, 2};
    auto droppedBefore = original;
    auto droppedBetween = original;

    CHECK(moveSlots(droppedBefore, endingChords, endingChords.front(), kCommonTime) == std::nullopt);
    CHECK(moveSlots(droppedBetween, endingChords, endingChords.back(), kCommonTime) == std::nullopt);

    CHECK(droppedBefore == original);
    CHECK(droppedBetween == original);
}

TEST_CASE("the first ending's chords dropped right after the end sign leave a rest", "[slots]")
{
    auto section = sectionWithTwoSlotFirstEnding();
    const std::vector<std::size_t> endingChords{1, 2};

    CHECK(moveSlots(section, endingChords, endingChords.back() + 1, kCommonTime) == kRepeatEnd);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats),
                                       slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == sectionWithOneSlotFirstEnding().repeat);
}

TEST_CASE("a chord right after the end sign dropped before it joins the first ending", "[slots]")
{
    auto section = sectionWithOneSlotFirstEnding();

    CHECK(moveSlots(section, std::vector{kRepeatEnd}, kRepeatEnd, kCommonTime, SegmentSource::PreviousSlot) ==
          kRepeatEnd);

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == sectionWithTwoSlotFirstEnding().repeat);
}

TEST_CASE("moving every chord of an ending leaves one rest in it", "[slots]")
{
    const Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                    slot("D", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats)},
                          .repeat = Repeat{.firstEndingSlotCount = 2}};

    CHECK(slotsErasedByMove(section, std::vector<std::size_t>{1, 2, 3}) == std::vector<std::size_t>{2, 3});
}

TEST_CASE("moving chords that leave rests in a full section changes nothing", "[slots]")
{
    const auto original = fullWithChordInOnlyEndingSlot();
    auto section = original;
    const std::vector<std::size_t> from{1};

    CHECK_FALSE(canInsertSlotsFrom(section, from, false, kCommonTime));
    CHECK(moveSlots(section, from, original.slots.size(), kCommonTime) == std::nullopt);
    CHECK(section == original);
}

TEST_CASE("chords across a repeat's end dropped inside its sign grow the body", "[slots]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2};
    auto section = withRepeat(fourChords(), repeat);

    REQUIRE(
        moveSlots(section, std::vector<std::size_t>{2, 3}, repeat.bodyEnd(), kCommonTime, SegmentSource::PreviousSlot)
            .has_value());

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("chords across a repeat's start dropped at their start stay before it", "[slots]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    CHECK(moveSlots(section, std::vector<std::size_t>{0, 1}, kFirstSlot, kCommonTime, SegmentSource::NextSlot) ==
          kFirstSlot);

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
}

TEST_CASE("copying chords leaves the originals", "[slots]")
{
    auto section = fourChords();

    CHECK(copySlots(section, std::vector<std::size_t>{0, 1}, kSectionEnd, kCommonTime) == kSectionEnd);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)});
}

TEST_CASE("copying more chords than fit changes nothing", "[slots]")
{
    auto section = fullSection();
    section.slots.pop_back();
    const auto original = section;

    CHECK(copySlots(section, std::vector<std::size_t>{0, 1}, kFirstSlot, kCommonTime) == std::nullopt);

    CHECK(section == original);
}

TEST_CASE("chords copied to a repeat's end sign join the segment they are given", "[slots]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2};
    const std::vector<std::size_t> copied{0, 3};
    auto inside = withRepeat(fourChords(), repeat);
    auto after = inside;

    CHECK(copySlots(inside, copied, repeat.bodyEnd(), kCommonTime, SegmentSource::PreviousSlot) == repeat.bodyEnd());
    CHECK(copySlots(after, copied, repeat.bodyEnd(), kCommonTime, SegmentSource::NextSlot) == repeat.bodyEnd());

    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 4});
    CHECK(after.repeat == repeat);
}

TEST_CASE("a section of 64 one-bar chords is full", "[slots]")
{
    CHECK(isFull(oneBarChords(kBarsInFullSection), kCommonTime));
    CHECK_FALSE(isFull(oneBarChords(kBarsInFullSection - 1), kCommonTime));
}

TEST_CASE("a section holds 256 quarter-note chords before it is full", "[slots]")
{
    auto section = fullSection();
    CHECK(isFull(section, kCommonTime));

    section.slots.pop_back();
    CHECK_FALSE(isFull(section, kCommonTime));
}

TEST_CASE("bars count in each of the section's time signatures", "[slots]")
{
    constexpr double kFourFourBeats = 32 * kCommonTimeBarBeats;
    constexpr double kThreeFourBeats = 32 * 3.0;
    const Section section{.meter = theory::Meter{.changes = {{.startBeats = kFourFourBeats, .numerator = 3}}}};

    CHECK(maxLengthInBeats(section, kCommonTime) == kFourFourBeats + kThreeFourBeats);
}

TEST_CASE("a repeat's bars count once", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection - 1);
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = kMaxPassCount};

    CHECK(insertChord(section, section.slots.size(), chordNamed("C"), kCommonTime));
    CHECK(isFull(section, kCommonTime));
}

TEST_CASE("a new chord that would cross bar 64 is refused", "[slots]")
{
    auto section = fullSection();
    section.slots.pop_back();
    const auto original = section;

    CHECK_FALSE(canInsertBar(section, section.slots.size(), kCommonTime));
    CHECK_FALSE(insertChord(section, section.slots.size(), chordNamed("C"), kCommonTime));
    CHECK(section == original);
}

TEST_CASE("a resized chord ends at bar 64 at the latest", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection - 1);

    resizeSlots(section, kFirstChord, 0, kTwoBars + kCommonTimeBarBeats, kQuarterNote, kCommonTime);

    CHECK(section.slots.front().lengthBeats == kTwoBars);
    CHECK(isFull(section, kCommonTime));
}

TEST_CASE("a chord made shorter in a full section can get its length back", "[slots]")
{
    const auto original = oneBarChords(kBarsInFullSection);
    auto section = original;

    resizeSlots(section, kFirstChord, 0, kQuarterNote, kQuarterNote, kCommonTime);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);
    resizeSlots(section, kFirstChord, 0, kCommonTimeBarBeats, kQuarterNote, kCommonTime);

    CHECK(section == original);
}

TEST_CASE("lengthening a chord in a full section never shortens it", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection - 1);
    section.slots.insert(section.slots.begin(), {slot("Em", 1.5), slot("C", 2.5)});
    const auto original = section;

    resizeSlots(section, kFirstChord, 0, kHalfBar, kQuarterNote, kCommonTime);

    CHECK(section == original);
}

TEST_CASE("resizing several chords changes each by the same number of beats", "[slots]")
{
    auto section = unevenChords();

    resizeSlots(section, std::vector<std::size_t>{0, 2}, 2, 9.0, kQuarterNote, kCommonTime);
    CHECK(section.slots ==
          std::vector{slot("Em", 5.0), slot("C", kHalfBar), slot("G", 3.0), slot("D", kCommonTimeBarBeats)});

    resizeSlots(section, std::vector<std::size_t>{0, 2}, 2, 9.0, kQuarterNote, kCommonTime);
    CHECK(section == unevenChords());
}

TEST_CASE("several chords change by as much as the snapped end moves", "[slots]")
{
    Section section{.slots = {slot("Em", 1.5), slot("C", kHalfBar)}};

    resizeSlots(section, std::vector<std::size_t>{0, 1}, 0, 2.6, kQuarterNote, kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", 3.0), slot("C", 3.5)});
}

TEST_CASE("several chords stop getting shorter when the shortest is one grid step", "[slots]")
{
    auto section = unevenChords();

    resizeSlots(section, std::vector<std::size_t>{0, 1}, 1, kHalfBar, kQuarterNote, kCommonTime);

    CHECK(section.slots ==
          std::vector{slot("Em", 3.0), slot("C", kQuarterNote), slot("G", kHalfBar), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("shortening several chords changes nothing if one is under a grid step", "[slots]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kSixteenthNote)}};
    auto section = original;

    resizeSlots(section, std::vector<std::size_t>{0, 1}, 0, 3.0, kEighthNote, kCommonTime);

    CHECK(section == original);
}

TEST_CASE("several chords stop getting longer when the longest is 256 beats", "[slots]")
{
    Section section{.slots = {slot("Em", kMaxSlotBeats - kQuarterNote), slot("C", kCommonTimeBarBeats)}};

    resizeSlots(section, std::vector<std::size_t>{0, 1}, 1, kMaxSlotBeats + kTwoBars, kQuarterNote, kEightFour);

    CHECK(section.slots == std::vector{slot("Em", kMaxSlotBeats), slot("C", 5.0)});
}

TEST_CASE("several chords stop getting longer together at bar 64", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection - 1);

    resizeSlots(section, std::vector<std::size_t>{0, 1, 2}, 2, 20.0, kQuarterNote, kCommonTime);

    const std::vector resized(section.slots.begin(), section.slots.begin() + 3);
    CHECK(resized == std::vector(3, slot("Em", 5.0)));
    CHECK(beatsLeft(section, kCommonTime) == kQuarterNote);
}

TEST_CASE("chords in a section past bar 64 can only get shorter", "[slots]")
{
    const auto original = oneBarChords(kBarsInFullSection);
    const std::vector<std::size_t> indices{0, 1};
    auto section = original;

    resizeSlots(section, indices, 1, 9.0, kQuarterNote, kTwoFour);
    CHECK(section == original);

    resizeSlots(section, indices, 1, 7.0, kQuarterNote, kTwoFour);
    CHECK(section.slots[0].lengthBeats == 3.0);
    CHECK(section.slots[1].lengthBeats == 3.0);
}

TEST_CASE("doubling chords past bar 64 is refused", "[slots]")
{
    const auto section = oneBarChords(kBarsInFullSection - 1);

    CHECK(canMultiplySlotLengths(section, std::vector<std::size_t>{0}, kDoubled, kHalfBar, kCommonTime));
    CHECK_FALSE(canMultiplySlotLengths(section, std::vector<std::size_t>{0, 1}, kDoubled, kHalfBar, kCommonTime));
}

TEST_CASE("a section past bar 64 after a time signature change keeps its chords", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection);
    const auto original = section;

    CHECK_FALSE(isPastMaxLength(section, kCommonTime));
    CHECK(isPastMaxLength(section, kTwoFour));
    CHECK(isFull(section, kTwoFour));
    CHECK_FALSE(insertRest(section, 0, kTwoFour));
    resizeSlots(section, kFirstChord, 0, kTwoBars, kQuarterNote, kTwoFour);
    CHECK(section == original);
    section.slots.front() = slot("C", kCommonTimeBarBeats);
    CHECK(moveSlot(section, 0, 2, kTwoFour));
    CHECK(section.slots[2] == slot("C", kCommonTimeBarBeats));
    CHECK(section.slots.size() == kBarsInFullSection);
}

TEST_CASE("only the slots that fit in the beats left are counted", "[slots]")
{
    const std::vector slots{slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("D", kQuarterNote)};

    CHECK(slotCountWithin(slots, kTwoBars) == 2);
    CHECK(slotCountWithin(slots, kCommonTimeBarBeats + kHalfBar) == 1);
}
