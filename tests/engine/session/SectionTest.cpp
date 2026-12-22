// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Section.h"

#include "SessionTestData.h"
#include "engine/theory/time/Beats.h"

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
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;
constexpr double kEighthNote = 0.5;
constexpr double kHalfBar = 2.0;

Section unevenChords()
{
    return {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar),
                      slot("D", kCommonTimeBarBeats)}};
}

Section fullWithChordInOnlyEndingSlot()
{
    Section section{.slots = std::vector(kMaxSlotsPerSection, noChord(kCommonTimeBarBeats))};
    section.slots[1] = slot("Em", kCommonTimeBarBeats);
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1})}};
    return section;
}

} // namespace

TEST_CASE("a new chord lasts one bar of the song meter", "[session]")
{
    Section section;

    insertChord(section, 0, sessionChord("Em"), kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a section's own meter sets the length of a new chord", "[session]")
{
    Section section{.meter = theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};

    insertChord(section, 0, sessionChord("Em"), kCommonTime);

    CHECK(section.slots.front().lengthBeats == 3.0);
}

TEST_CASE("a new chord lasts one bar of the meter where it starts", "[session]")
{
    const theory::Meter meter{.changes = {{.startBeats = 4.0, .numerator = 3, .denominator = 4}}};
    Section section{.slots = {slot("Em", kCommonTimeBarBeats)}};

    insertChord(section, 1, sessionChord("C"), meter);

    CHECK(section.slots.back() == slot("C", 3.0));
}

TEST_CASE("an inserted rest pushes later chords back by one bar", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", 2.0)}};

    insertNoChord(section, 1, kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(section.startBeatsOf(2) == 8.0);
    CHECK(section.lengthBeats() == 10.0);
}

TEST_CASE("deleting a chord closes the gap", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", 2.0)}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(section.startBeatsOf(1) == 4.0);
}

TEST_CASE("moving a chord later shifts the chords it passes back", "[session]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0), slot("D", kCommonTimeBarBeats)}};

    moveSlot(section, 0, 2);

    CHECK(section.slots ==
          std::vector{slot("C", 2.0), slot("G", 2.0), slot("Em", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("moving a chord earlier shifts the chords it passes forward", "[session]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0), slot("D", kCommonTimeBarBeats)}};

    moveSlot(section, 3, 0);

    CHECK(section.slots ==
          std::vector{slot("D", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("moving a chord to its own place changes nothing", "[session]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0)}};
    Section section = original;

    moveSlot(section, 1, 1);

    CHECK(section == original);
}

TEST_CASE("a copied chord keeps its length and leaves the original", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0)}};

    CHECK(copySlot(section, 1, 0));

    CHECK(section.slots ==
          std::vector{slot("C", 2.0), slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("a chord can be copied after the last one", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", 2.0)}};

    CHECK(copySlot(section, 0, 2));

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("C", 2.0), slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a copy into a full section changes nothing", "[session]")
{
    const Section original{.slots = std::vector(kMaxSlotsPerSection, slot("Em", kCommonTimeBarBeats))};
    Section section = original;

    CHECK_FALSE(copySlot(section, 0, 1));

    CHECK(section == original);
}

TEST_CASE("a copy inside a repeat body makes the body longer", "[session]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 2, .endings = {}};

    copySlot(section, 2, 1);

    CHECK(section.repeat->bodySlotCount == 3);
}

TEST_CASE("a chord moved onto a later one replaces it and closes its old slot", "[session]")
{
    auto section = unevenChords();

    CHECK(moveSlotOnto(section, 0, 2) == 1);

    CHECK(section.slots == std::vector{slot("C", kHalfBar), slot("Em", kHalfBar), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a chord moved onto an earlier one replaces it and closes its old slot", "[session]")
{
    auto section = unevenChords();

    CHECK(moveSlotOnto(section, 3, 1) == 1);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("D", kHalfBar), slot("G", kHalfBar)});
}

TEST_CASE("a chord moved onto a rest fills it", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{slot("Em", kHalfBar)});
}

TEST_CASE("a rest moved onto a chord replaces it with a rest", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 1, 0) == 0);

    CHECK(section.slots == std::vector{noChord(kCommonTimeBarBeats)});
}

TEST_CASE("a rest moved onto a rest leaves one rest", "[session]")
{
    Section section{.slots = {noChord(kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{noChord(kHalfBar)});
}

TEST_CASE("an ending's only chord moved onto another leaves a rest", "[session]")
{
    const auto original = fullWithChordInOnlyEndingSlot();
    auto section = original;

    CHECK(moveSlotOnto(section, 1, 2) == 2);

    CHECK(section.slots.size() == original.slots.size());
    CHECK(section.slots[1] == noChord(kCommonTimeBarBeats));
    CHECK(section.slots[2] == slot("Em", kCommonTimeBarBeats));
    CHECK(section.repeat == original.repeat);
}

TEST_CASE("moving the only chord of a repeat onto another removes the repeat", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}};
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a chord copied onto another keeps the slot's length", "[session]")
{
    auto section = unevenChords();

    CHECK(copySlotOnto(section, 0, 1));

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("Em", kHalfBar), slot("G", kHalfBar),
                                       slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a copy can replace a chord in a full section", "[session]")
{
    auto section = fullSection();
    section.slots[0] = slot("Em", kCommonTimeBarBeats);

    CHECK(copySlotOnto(section, 0, 1));

    CHECK(section.slots.size() == kMaxSlotsPerSection);
    CHECK(section.slots[1] == slot("Em", kQuarterNote));
}

TEST_CASE("a chord dropped on itself or past the end changes nothing", "[session]")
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

TEST_CASE("resizing snaps the chord's end to the grid", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};

    resizeSlot(section, 0, 2.3, kEighthNote);

    CHECK(section.slots.front().lengthBeats == 2.5);
    CHECK(section.startBeatsOf(1) == 2.5);
}

TEST_CASE("a resized chord keeps at least one grid step", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats)}};

    resizeSlot(section, 0, 0.1, kQuarterNote);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);

    resizeSlot(section, 0, -3.0, kQuarterNote);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);
}

TEST_CASE("grid lines count from the section start", "[session]")
{
    Section section{.slots = {slot("Em", 1.5), slot("G", kCommonTimeBarBeats)}};

    resizeSlot(section, 1, 2.2, kQuarterNote);
    CHECK(section.slots.back().lengthBeats == 2.5);

    resizeSlot(section, 1, 0.1, kQuarterNote);
    CHECK(section.slots.back().lengthBeats == 1.5);
}

TEST_CASE("a chord starting just before a grid line keeps one grid step", "[session]")
{
    constexpr double kSixteenthNote = 0.25;
    constexpr double kOneTick = 1.0 / 960.0;
    Section section{.slots = {slot("Em", kCommonTimeBarBeats - kOneTick), slot("G", kCommonTimeBarBeats)}};

    resizeSlot(section, 1, 0.0, kSixteenthNote);

    CHECK(section.slots.back().lengthBeats >= kSixteenthNote);
    CHECK_THAT(section.lengthBeats(),
               Catch::Matchers::WithinAbs(kCommonTimeBarBeats + kSixteenthNote, theory::kBeatTolerance));
}

TEST_CASE("an end halfway between grid lines snaps to the later line", "[session]")
{
    constexpr double kEighthTriplet = 1.0 / 3.0;
    constexpr double kOneAndAHalfSteps = 1.5 * kEighthTriplet;
    Section section{.slots = {slot("Em", kEighthTriplet), slot("C", kEighthTriplet), slot("G", kCommonTimeBarBeats)}};

    resizeSlot(section, 2, kOneAndAHalfSteps, kEighthTriplet);

    CHECK_THAT(section.slots.back().lengthBeats,
               Catch::Matchers::WithinAbs(2 * kEighthTriplet, theory::kBeatTolerance));
}

TEST_CASE("a resize without a finite length or grid step changes nothing", "[session]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    Section section = original;

    resizeSlot(section, 0, std::numeric_limits<double>::quiet_NaN(), kQuarterNote);
    resizeSlot(section, 0, std::numeric_limits<double>::infinity(), kQuarterNote);
    resizeSlot(section, 0, 2.0, 0.0);
    resizeSlot(section, 0, 2.0, -kQuarterNote);
    resizeSlot(section, 0, 2.0, std::numeric_limits<double>::quiet_NaN());

    CHECK(section == original);
}

TEST_CASE("triplet grid lines stay reachable after several chords", "[session]")
{
    constexpr double kEighthTriplet = 1.0 / 3.0;
    constexpr std::size_t kTripletChords = 7;
    Section section{.slots = std::vector(kTripletChords, slot("Em", kEighthTriplet))};
    section.slots.push_back(slot("G", kCommonTimeBarBeats));

    resizeSlot(section, kTripletChords, 0.0, kEighthTriplet);

    CHECK_THAT(section.slots.back().lengthBeats, Catch::Matchers::WithinAbs(kEighthTriplet, theory::kBeatTolerance));
}

TEST_CASE("moving a chord's start hands the time to the chord before", "[session]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}};

    moveSlotStart(section, 1, 5.3, kEighthNote);

    CHECK(section.slots == std::vector{slot("Em", 5.5), slot("G", 2.5), slot("C", kCommonTimeBarBeats)});
}

TEST_CASE("a moved start leaves both chords at least one grid step", "[session]")
{
    Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};

    moveSlotStart(section, 1, 20.0, kQuarterNote);
    CHECK(section.slots == std::vector{slot("Em", 7.0), slot("G", kQuarterNote)});

    moveSlotStart(section, 1, -3.0, kQuarterNote);
    CHECK(section.slots == std::vector{slot("Em", kQuarterNote), slot("G", 7.0)});
}

TEST_CASE("a moved start keeps the earlier chord at most 256 beats long", "[session]")
{
    constexpr double kTwoBars = 2 * kCommonTimeBarBeats;
    Section section{.slots = {slot("Em", kMaxSlotBeats - kCommonTimeBarBeats), slot("G", kTwoBars)}};

    moveSlotStart(section, 1, kMaxSlotBeats + kTwoBars, kQuarterNote);

    CHECK(section.slots == std::vector{slot("Em", kMaxSlotBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("the first chord's start stays put", "[session]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    Section section = original;

    moveSlotStart(section, 0, 2.0, kQuarterNote);
    moveSlotStart(section, 1, std::numeric_limits<double>::quiet_NaN(), kQuarterNote);
    moveSlotStart(section, 1, 2.0, 0.0);

    CHECK(section == original);
}

TEST_CASE("slot edits at a missing index change nothing", "[session]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
    Section section = original;

    insertChord(section, 3, sessionChord("C"), kCommonTime);
    insertNoChord(section, 3, kCommonTime);
    deleteSlot(section, 2);
    moveSlot(section, 2, 0);
    moveSlot(section, 0, 2);
    resizeSlot(section, 2, kQuarterNote, kQuarterNote);
    moveSlotStart(section, 2, kQuarterNote, kQuarterNote);

    CHECK(section == original);
}

TEST_CASE("the start past the last slot is the section length", "[session]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", 2.0)}};

    CHECK(section.startBeatsOf(5) == section.lengthBeats());
}

TEST_CASE("deleting a chord in the repeat shortens it", "[session]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    deleteSlot(section, 1);

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("deleting a chord before the repeat moves it up", "[session]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};

    deleteSlot(section, 0);

    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 1});
}

TEST_CASE("deleting the only chord of a repeat without endings removes it", "[session]")
{
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)}, .repeat = Repeat{}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{slot("D", kCommonTimeBarBeats)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("deleting the only chord of an ending leaves a rest", "[session]")
{
    const Repeat repeat{.endings = {ending(1, {1})}};
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", 2.0)}, .repeat = repeat};

    deleteSlot(section, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), noChord(2.0)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("deleting the only chord of a body with endings leaves a rest", "[session]")
{
    const Repeat repeat{.endings = {ending(1, {1})}};
    Section section{.slots = {slot("C", 2.0), slot("G", kCommonTimeBarBeats)}, .repeat = repeat};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(2.0), slot("G", kCommonTimeBarBeats)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("deleting the rest left in an ending removes the ending", "[session]")
{
    Section section{
        .slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.endings = {ending(1, {1}), ending(1, {2})}}};

    deleteSlot(section, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.endings = {ending(1, {2})}});
}

TEST_CASE("deleting the rest left in the body removes the repeat", "[session]")
{
    Section section{.slots = {noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
                    .repeat = Repeat{.endings = {ending(1, {1})}}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{slot("D", kCommonTimeBarBeats)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a chord inserted at the start sign takes the segment it is given", "[session]")
{
    const Section original{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};
    Section before = original;
    Section inside = original;

    insertChord(before, 1, sessionChord("Am"), kCommonTime, SegmentSource::PreviousSlot);
    insertChord(inside, 1, sessionChord("Am"), kCommonTime, SegmentSource::NextSlot);

    CHECK(before.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
}

TEST_CASE("a chord inserted at the end sign takes the segment it is given", "[session]")
{
    const Section original{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};
    Section inside = original;
    Section after = original;

    insertChord(inside, 2, sessionChord("Am"), kCommonTime, SegmentSource::PreviousSlot);
    insertChord(after, 2, sessionChord("Am"), kCommonTime, SegmentSource::NextSlot);

    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
    CHECK(after.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a rest inserted between endings takes the segment it is given", "[session]")
{
    const Section original{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.endings = {ending(1, {1}), ending(1, {2})}}};
    Section first = original;
    Section second = original;

    insertNoChord(first, 2, kCommonTime, SegmentSource::PreviousSlot);
    insertNoChord(second, 2, kCommonTime, SegmentSource::NextSlot);

    CHECK(first.repeat->endings == std::vector{ending(2, {1}), ending(1, {2})});
    CHECK(second.repeat->endings == std::vector{ending(1, {1}), ending(2, {2})});
}

TEST_CASE("moving a chord out of the repeat shortens it", "[session]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    moveSlot(section, 1, 3);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                       slot("D", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("moving a chord into the repeat grows it", "[session]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    moveSlot(section, 0, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
}

TEST_CASE("moving the only chord of an ending leaves a rest", "[session]")
{
    const Repeat repeat{.endings = {ending(1, {1}), ending(1, {2})}};
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", 2.0), slot("D", kCommonTimeBarBeats),
                              slot("B7", kCommonTimeBarBeats)},
                    .repeat = repeat};

    CHECK(moveSlot(section, 1, 4));
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), noChord(2.0), slot("D", kCommonTimeBarBeats),
                                       slot("B7", kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("dropping a chord on its own place keeps the repeat", "[session]")
{
    const Section loneBody{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                           .repeat = Repeat{.endings = {ending(1, {1})}}};
    const Section twoChordBody{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                               .repeat = Repeat{.bodySlotCount = 2}};
    Section first = loneBody;
    Section second = twoChordBody;

    moveSlot(first, 0, 0);
    moveSlot(second, 1, 1, SegmentSource::PreviousSlot);

    CHECK(first == loneBody);
    CHECK(second == twoChordBody);
}

TEST_CASE("dropping the only slot of a body or ending on its own place keeps it", "[session]")
{
    const Section loneBody{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                           .repeat = Repeat{}};
    const Section restEnding{
        .slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.endings = {ending(1, {1}), ending(1, {2})}}};
    Section body = loneBody;
    Section rest = restEnding;

    moveSlot(body, 0, 0);
    moveSlot(rest, 1, 1, SegmentSource::PreviousSlot);

    CHECK(body == loneBody);
    CHECK(rest == restEnding);
}

TEST_CASE("dropping a chord past the end sign moves it out of the body", "[session]")
{
    Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)},
                    .repeat = Repeat{.bodySlotCount = 2}};

    moveSlot(section, 1, 1, SegmentSource::NextSlot);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.bodySlotCount = 1});
}

TEST_CASE("inserting into a full section changes nothing", "[session]")
{
    Section section{.slots = std::vector(kMaxSlotsPerSection, slot("Em", kCommonTimeBarBeats))};
    const auto original = section;

    CHECK(isFull(section));
    CHECK_FALSE(insertChord(section, 0, sessionChord("C"), kCommonTime));
    CHECK_FALSE(insertNoChord(section, 0, kCommonTime));
    CHECK(section == original);
}

TEST_CASE("an insert reports that it added a slot", "[session]")
{
    Section section;

    CHECK(insertChord(section, 0, sessionChord("Em"), kCommonTime));
    CHECK(insertNoChord(section, 1, kCommonTime));
    CHECK(section.slots.size() == 2);
}

TEST_CASE("a move that would leave a rest in a full section changes nothing", "[session]")
{
    auto section = fullWithChordInOnlyEndingSlot();
    const auto original = section;

    CHECK_FALSE(moveSlot(section, 1, 3));
    CHECK(section == original);
}

TEST_CASE("a move that closes its slot works in a full section", "[session]")
{
    auto section = fullWithChordInOnlyEndingSlot();

    CHECK(moveSlot(section, 2, 3));
}

TEST_CASE("a resized chord is at most 256 beats long", "[session]")
{
    auto section = fourChords();

    resizeSlot(section, 1, kMaxSlotBeats + kCommonTimeBarBeats, kQuarterNote);

    CHECK(section.slots[1].lengthBeats == kMaxSlotBeats);
    CHECK(section.slots[2] == fourChords().slots[2]);
}

TEST_CASE("a chord at the length limit still ends on the grid", "[session]")
{
    constexpr double kThreeFourBar = 3.0;
    constexpr double kEightyFiveBars = 85 * kThreeFourBar;
    Section section{.slots = {slot("Em", kThreeFourBar)}};

    resizeSlot(section, 0, kMaxSlotBeats + kThreeFourBar, kThreeFourBar);

    CHECK(section.slots.front().lengthBeats == kEightyFiveBars);
}

TEST_CASE("a new chord is at most 256 beats long", "[session]")
{
    constexpr std::int32_t kLongBarNumerator = 65;
    const theory::Meter longBars{.changes = {{.numerator = kLongBarNumerator, .denominator = 1}}};
    Section section;

    CHECK(insertChord(section, 0, sessionChord("Em"), longBars));
    CHECK(section.slots.front().lengthBeats == kMaxSlotBeats);
}

TEST_CASE("a new chord is not inserted for a bar without length", "[session]")
{
    const theory::Meter emptyBars{.changes = {{.numerator = 0}}};
    Section section;

    CHECK_FALSE(insertNoChord(section, 0, emptyBars));
    CHECK(section.slots.empty());
}

TEST_CASE("a chord without notes is not inserted", "[session]")
{
    auto section = fourChords();

    CHECK_FALSE(insertChord(section, 0, SessionChord{}, kCommonTime));
    CHECK(section == fourChords());
}

TEST_CASE("slot lengths a rounding error apart are equal", "[section]")
{
    constexpr double kTenth = 0.1;
    constexpr double kFifth = 0.2;
    constexpr double kSum = 0.3;
    CHECK(noChord(kTenth + kFifth) == noChord(kSum));
    CHECK_FALSE(noChord(kSum) == noChord(kFifth));
}

TEST_CASE("clearing keeps only the name and id", "[session]")
{
    Section section{.name = "Verse",
                    .role = SectionRole::Verse,
                    .moods = {"dark"},
                    .meter = kCommonTime,
                    .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)},
                    .repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 2}};
    REQUIRE_FALSE(isCleared(section));
    const auto id = section.id;

    clearSection(section);

    CHECK(section.id == id);
    CHECK(section == Section{.name = "Verse"});
    CHECK(isCleared(section));
}

TEST_CASE("renaming trims spaces", "[session]")
{
    Section section{.name = "Section 2"};

    CHECK(renameSection(section, "  Chorus "));
    CHECK(section.name == "Chorus");
}

TEST_CASE("renaming cuts a long name to the limit in characters", "[session]")
{
    std::string longName;
    for (std::size_t count = 0; count <= kMaxSectionNameLength; ++count)
    {
        longName += "é";
    }
    Section section{.name = "Verse"};

    CHECK(renameSection(section, longName));
    CHECK(section.name == longName.substr(0, longName.size() - std::string("é").size()));
}

TEST_CASE("a truncated name loses the spaces at its new end", "[session]")
{
    const auto name = std::string(kMaxSectionNameLength - 1, 'a') + "  b";

    CHECK(sectionNameFrom(name) == std::string(kMaxSectionNameLength - 1, 'a'));
}

TEST_CASE("an empty name keeps the old one", "[session]")
{
    Section section{.name = "Verse"};

    CHECK_FALSE(renameSection(section, "   "));
    CHECK(section.name == "Verse");
}

namespace
{

constexpr double kDoubled = 2.0;
constexpr double kHalved = 0.5;
constexpr std::size_t kPastedCount = 2;
constexpr std::size_t kBodySlots = 2;
constexpr std::size_t kLastBodySlot = kBodySlots - 1;
constexpr std::size_t kFirstEndingSlot = 1;
constexpr std::size_t kAfterEndings = 3;
constexpr std::size_t kFirstSlot = 0;
constexpr std::size_t kSecondSlot = 1;
constexpr std::size_t kSectionEnd = 4;
constexpr std::size_t kFirstDroppedAfterRemovingTwo = kSectionEnd - 2;

std::vector<ChordSlot> twoChords()
{
    return {slot("A", kCommonTimeBarBeats), slot("B", kCommonTimeBarBeats)};
}

Section sectionWithOneSlotEndings()
{
    return withRepeat(
        fourChords(),
        {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});
}

} // namespace

TEST_CASE("deleting several chords closes every gap", "[session]")
{
    auto section = fourChords();

    deleteSlots(section, std::vector<std::size_t>{0, 2});

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("deleting an ending's only chord among several leaves a rest", "[session]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 1, .endings = {ending(1, {1})}});

    deleteSlots(section, std::vector<std::size_t>{1, 2});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(section.repeat->endings == std::vector{ending(1, {1})});
}

TEST_CASE("cutting chords leaves rests of the same length", "[session]")
{
    auto section = unevenChords();

    cutSlots(section, std::vector<std::size_t>{0, 1});

    CHECK(section.slots == std::vector{noChord(kCommonTimeBarBeats), noChord(kHalfBar), slot("G", kHalfBar),
                                       slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("cut chords at the end of the section are removed", "[session]")
{
    auto section = fourChords();

    cutSlots(section, std::vector<std::size_t>{1, 3});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("a cut keeps a rest that was already at the end", "[session]")
{
    Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}};

    cutSlots(section, std::vector<std::size_t>{1});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
}

TEST_CASE("a cut keeps the bars before an ending chord that stays a rest", "[session]")
{
    auto section = withRepeat(
        {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}},
        {.startSlot = 0, .bodySlotCount = kBodySlots, .endings = {ending(1, {1})}});

    cutSlots(section, std::vector<std::size_t>{1, 2});

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(section.repeat->bodySlotCount == kBodySlots);
}

TEST_CASE("cutting the last bar of a repeat leaves the repeat", "[session]")
{
    const Repeat oneBarRepeat{.startSlot = 1, .bodySlotCount = 1, .passCount = 4};
    auto section =
        withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}}, oneBarRepeat);

    cutSlots(section, std::vector<std::size_t>{1});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(section.repeat == oneBarRepeat);
}

TEST_CASE("cutting a rest at the end of an ending keeps the ending", "[session]")
{
    auto section = withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}},
                              {.startSlot = 0, .bodySlotCount = 1, .endings = {ending(1, {1})}});
    const auto repeat = section.repeat;

    cutSlots(section, std::vector<std::size_t>{1});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("pasting after a repeat body's last chord joins the body", "[session]")
{
    auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, kLastBodySlot, pasted);

    CHECK(result.first == kBodySlots);
    CHECK(result.count == kPastedCount);
    CHECK(section.repeat->bodySlotCount == kBodySlots + kPastedCount);
}

TEST_CASE("pasting after an ending chord goes after the repeat", "[session]")
{
    auto section = sectionWithOneSlotEndings();
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, kFirstEndingSlot, pasted);

    CHECK(result.first == kAfterEndings);
    CHECK(section.repeat->endings == std::vector{ending(1, {1}), ending(1, {2})});
    CHECK(section.slots[kAfterEndings] == pasted[0]);
    CHECK(section.slots[kAfterEndings + 1] == pasted[1]);
    CHECK(section.slots[kAfterEndings + kPastedCount] == slot("D", kCommonTimeBarBeats));
}

TEST_CASE("pasting with nothing selected goes after everything", "[session]")
{
    auto section = sectionWithOneSlotEndings();
    section.slots.pop_back();
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, std::nullopt, pasted);

    CHECK(result.first == kAfterEndings);
    CHECK(section.slots.size() == kAfterEndings + kPastedCount);
    CHECK(section.slots[kAfterEndings] == pasted[0]);
    CHECK(section.slots[kAfterEndings + 1] == pasted[1]);
    CHECK(section.repeat->endings == std::vector{ending(1, {1}), ending(1, {2})});
}

TEST_CASE("pasting into a full section takes what fits", "[session]")
{
    auto section = fullSection();
    section.slots.pop_back();
    const auto pasted = twoChords();

    const auto result = pasteSlots(section, kFirstSlot, pasted);

    CHECK(result.first == kSecondSlot);
    CHECK(result.count == 1);
    CHECK(section.slots[kSecondSlot] == pasted[0]);
    CHECK(isFull(section));
}

TEST_CASE("doubling chords doubles each length", "[session]")
{
    auto section = unevenChords();

    multiplySlotLengths(section, std::vector<std::size_t>{1, 2}, kDoubled);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("halving is refused below the shortest length", "[session]")
{
    const auto section = unevenChords();
    const std::vector<std::size_t> indices{1};

    CHECK_FALSE(canMultiplySlotLengths(section, indices, kHalved, kHalfBar * 2));
    CHECK(canMultiplySlotLengths(section, indices, kHalved, kHalfBar / 2));
}

TEST_CASE("doubling is refused past the longest chord", "[session]")
{
    const Section section{.slots = {slot("Em", kMaxSlotBeats), slot("C", kCommonTimeBarBeats)}};

    CHECK_FALSE(canMultiplySlotLengths(section, std::vector<std::size_t>{0}, kDoubled, kHalfBar));
    CHECK(canMultiplySlotLengths(section, std::vector<std::size_t>{1}, kDoubled, kHalfBar));
}

TEST_CASE("moving two chords to the end puts them side by side", "[session]")
{
    auto section = fourChords();

    CHECK(moveSlots(section, std::vector<std::size_t>{0, 2}, kSectionEnd) == kFirstDroppedAfterRemovingTwo);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("moving chords to the start keeps their order", "[session]")
{
    auto section = fourChords();

    CHECK(moveSlots(section, std::vector<std::size_t>{1, 3}, kFirstSlot) == kFirstSlot);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("moving chords to where they already are changes nothing", "[session]")
{
    const auto original = fourChords();
    auto section = original;

    CHECK(moveSlots(section, std::vector<std::size_t>{1, 2}, 2) == std::nullopt);

    CHECK(section == original);
}

TEST_CASE("moving ending chords to where they already are changes nothing", "[session]")
{
    const auto original = sectionWithOneSlotEndings();
    const std::vector<std::size_t> endingChords{1, 2};
    auto droppedBefore = original;
    auto droppedBetween = original;

    CHECK(moveSlots(droppedBefore, endingChords, endingChords.front()) == std::nullopt);
    CHECK(moveSlots(droppedBetween, endingChords, endingChords.back()) == std::nullopt);

    CHECK(droppedBefore == original);
    CHECK(droppedBetween == original);
}

TEST_CASE("ending chords dropped right after themselves leave rests", "[session]")
{
    auto section = sectionWithOneSlotEndings();
    const std::vector<std::size_t> endingChords{1, 2};
    const auto rightAfter = endingChords.back() + 1;

    CHECK(moveSlots(section, endingChords, rightAfter) == rightAfter);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats),
                                       noChord(kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("moving every chord of an ending leaves one rest in it", "[session]")
{
    const Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                    slot("D", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats)},
                          .repeat = Repeat{.endings = {ending(2, {1})}}};

    CHECK(slotsErasedByMove(section, std::vector<std::size_t>{1, 2, 3}) == std::vector<std::size_t>{2, 3});
}

TEST_CASE("moving chords that leave rests in a full section changes nothing", "[session]")
{
    const auto original = fullWithChordInOnlyEndingSlot();
    auto section = original;
    const std::vector<std::size_t> from{1};

    CHECK_FALSE(canInsertSlotsFrom(section, from, false));
    CHECK(moveSlots(section, from, original.slots.size()) == std::nullopt);
    CHECK(section == original);
}

TEST_CASE("chords across a repeat's end dropped inside its sign grow the body", "[session]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2};
    auto section = withRepeat(fourChords(), repeat);

    REQUIRE(
        moveSlots(section, std::vector<std::size_t>{2, 3}, repeat.bodyEnd(), SegmentSource::PreviousSlot).has_value());

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
}

TEST_CASE("chords across a repeat's start dropped at their start stay before it", "[session]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    CHECK(moveSlots(section, std::vector<std::size_t>{0, 1}, kFirstSlot, SegmentSource::NextSlot) == kFirstSlot);

    CHECK(section.slots == fourChords().slots);
    CHECK(section.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
}

TEST_CASE("copying chords leaves the originals", "[session]")
{
    auto section = fourChords();

    CHECK(copySlots(section, std::vector<std::size_t>{0, 1}, kSectionEnd) == kSectionEnd);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                       slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats),
                                       slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)});
}

TEST_CASE("copying more chords than fit changes nothing", "[session]")
{
    auto section = fullSection();
    section.slots.pop_back();
    const auto original = section;

    CHECK(copySlots(section, std::vector<std::size_t>{0, 1}, kFirstSlot) == std::nullopt);

    CHECK(section == original);
}

TEST_CASE("chords copied to a repeat's end sign take the segment they are given", "[session]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2};
    const std::vector<std::size_t> copied{0, 3};
    auto inside = withRepeat(fourChords(), repeat);
    auto after = inside;

    CHECK(copySlots(inside, copied, repeat.bodyEnd(), SegmentSource::PreviousSlot) == repeat.bodyEnd());
    CHECK(copySlots(after, copied, repeat.bodyEnd(), SegmentSource::NextSlot) == repeat.bodyEnd());

    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 4});
    CHECK(after.repeat == repeat);
}
