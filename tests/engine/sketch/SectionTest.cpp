// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Section.h"

#include "SketchTestData.h"
#include "engine/analysis/Beats.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;
constexpr double kEighthNote = 0.5;
constexpr double kHalfBar = 2.0;

Section unevenChords()
{
    return {.slots = {slot("Em", kCommonTimeBar), slot("C", kHalfBar), slot("G", kHalfBar), slot("D", kCommonTimeBar)}};
}

Section fullWithChordInOnlyEndingSlot()
{
    Section section{.slots = std::vector(kMaxSlotsPerSection, noChord(kCommonTimeBar))};
    section.slots[1] = slot("Em", kCommonTimeBar);
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1})}};
    return section;
}

} // namespace

TEST_CASE("a new chord lasts one bar of the song meter", "[sketch]")
{
    Section section;

    insertChord(section, 0, sketchChord("Em"), kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar)});
}

TEST_CASE("a section's own meter sets the length of a new chord", "[sketch]")
{
    Section section{.meter = analysis::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};

    insertChord(section, 0, sketchChord("Em"), kCommonTime);

    CHECK(section.slots.front().lengthBeats == 3.0);
}

TEST_CASE("a new chord lasts one bar of the meter where it starts", "[sketch]")
{
    const analysis::Meter meter{.changes = {{.startBeats = 4.0, .numerator = 3, .denominator = 4}}};
    Section section{.slots = {slot("Em", kCommonTimeBar)}};

    insertChord(section, 1, sketchChord("C"), meter);

    CHECK(section.slots.back() == slot("C", 3.0));
}

TEST_CASE("an inserted rest pushes later chords back by one bar", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("G", 2.0)}};

    insertNoChord(section, 1, kCommonTime);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), noChord(kCommonTimeBar), slot("G", 2.0)});
    CHECK(section.startBeatsOf(2) == 8.0);
    CHECK(section.lengthBeats() == 10.0);
}

TEST_CASE("deleting a chord closes the gap", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), noChord(kCommonTimeBar), slot("G", 2.0)}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(kCommonTimeBar), slot("G", 2.0)});
    CHECK(section.startBeatsOf(1) == 4.0);
}

TEST_CASE("moving a chord later shifts the chords it passes back", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", 2.0), slot("G", 2.0), slot("D", kCommonTimeBar)}};

    moveSlot(section, 0, 2);

    CHECK(section.slots ==
          std::vector{slot("C", 2.0), slot("G", 2.0), slot("Em", kCommonTimeBar), slot("D", kCommonTimeBar)});
}

TEST_CASE("moving a chord earlier shifts the chords it passes forward", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", 2.0), slot("G", 2.0), slot("D", kCommonTimeBar)}};

    moveSlot(section, 3, 0);

    CHECK(section.slots ==
          std::vector{slot("D", kCommonTimeBar), slot("Em", kCommonTimeBar), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("moving a chord to its own place changes nothing", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("C", 2.0)}};
    Section section = original;

    moveSlot(section, 1, 1);

    CHECK(section == original);
}

TEST_CASE("a copied chord keeps its length and leaves the original", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", 2.0), slot("G", 2.0)}};

    CHECK(copySlot(section, 1, 0));

    CHECK(section.slots == std::vector{slot("C", 2.0), slot("Em", kCommonTimeBar), slot("C", 2.0), slot("G", 2.0)});
}

TEST_CASE("a chord can be copied after the last one", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", 2.0)}};

    CHECK(copySlot(section, 0, 2));

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("C", 2.0), slot("Em", kCommonTimeBar)});
}

TEST_CASE("a copy into a full section changes nothing", "[sketch]")
{
    const Section original{.slots = std::vector(kMaxSlotsPerSection, slot("Em", kCommonTimeBar))};
    Section section = original;

    CHECK_FALSE(copySlot(section, 0, 1));

    CHECK(section == original);
}

TEST_CASE("a copy inside a repeat body makes the body longer", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)}};
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 2, .endings = {}};

    copySlot(section, 2, 1);

    CHECK(section.repeat->bodySlotCount == 3);
}

TEST_CASE("a chord moved onto a later one replaces it and closes its old slot", "[sketch]")
{
    auto section = unevenChords();

    CHECK(moveSlotOnto(section, 0, 2) == 1);

    CHECK(section.slots == std::vector{slot("C", kHalfBar), slot("Em", kHalfBar), slot("D", kCommonTimeBar)});
}

TEST_CASE("a chord moved onto an earlier one replaces it and closes its old slot", "[sketch]")
{
    auto section = unevenChords();

    CHECK(moveSlotOnto(section, 3, 1) == 1);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("D", kHalfBar), slot("G", kHalfBar)});
}

TEST_CASE("a chord moved onto a rest fills it", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{slot("Em", kHalfBar)});
}

TEST_CASE("a rest moved onto a chord replaces it with a rest", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 1, 0) == 0);

    CHECK(section.slots == std::vector{noChord(kCommonTimeBar)});
}

TEST_CASE("a rest moved onto a rest leaves one rest", "[sketch]")
{
    Section section{.slots = {noChord(kCommonTimeBar), noChord(kHalfBar)}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{noChord(kHalfBar)});
}

TEST_CASE("an ending's only chord moved onto another leaves a rest", "[sketch]")
{
    const auto original = fullWithChordInOnlyEndingSlot();
    auto section = original;

    CHECK(moveSlotOnto(section, 1, 2) == 2);

    CHECK(section.slots.size() == original.slots.size());
    CHECK(section.slots[1] == noChord(kCommonTimeBar));
    CHECK(section.slots[2] == slot("Em", kCommonTimeBar));
    CHECK(section.repeat == original.repeat);
}

TEST_CASE("moving the only chord of a repeat onto another removes the repeat", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar)}};
    section.repeat = Repeat{.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {}};

    CHECK(moveSlotOnto(section, 0, 1) == 0);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a chord copied onto another keeps the slot's length", "[sketch]")
{
    auto section = unevenChords();

    CHECK(copySlotOnto(section, 0, 1));

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("Em", kHalfBar), slot("G", kHalfBar),
                                       slot("D", kCommonTimeBar)});
}

TEST_CASE("a copy can replace a chord in a full section", "[sketch]")
{
    auto section = fullSection();
    section.slots[0] = slot("Em", kCommonTimeBar);

    CHECK(copySlotOnto(section, 0, 1));

    CHECK(section.slots.size() == kMaxSlotsPerSection);
    CHECK(section.slots[1] == slot("Em", kQuarterNote));
}

TEST_CASE("a chord dropped on itself or past the end changes nothing", "[sketch]")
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

TEST_CASE("resizing snaps the chord's end to the grid", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar)}};

    resizeSlot(section, 0, 2.3, kEighthNote);

    CHECK(section.slots.front().lengthBeats == 2.5);
    CHECK(section.startBeatsOf(1) == 2.5);
}

TEST_CASE("a resized chord keeps at least one grid step", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar)}};

    resizeSlot(section, 0, 0.1, kQuarterNote);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);

    resizeSlot(section, 0, -3.0, kQuarterNote);
    CHECK(section.slots.front().lengthBeats == kQuarterNote);
}

TEST_CASE("grid lines count from the section start", "[sketch]")
{
    Section section{.slots = {slot("Em", 1.5), slot("G", kCommonTimeBar)}};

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
    Section section{.slots = {slot("Em", kEighthTriplet), slot("C", kEighthTriplet), slot("G", kCommonTimeBar)}};

    resizeSlot(section, 2, kOneAndAHalfSteps, kEighthTriplet);

    CHECK_THAT(section.slots.back().lengthBeats,
               Catch::Matchers::WithinAbs(2 * kEighthTriplet, analysis::kBeatTolerance));
}

TEST_CASE("a resize without a finite length or grid step changes nothing", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar)}};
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
    section.slots.push_back(slot("G", kCommonTimeBar));

    resizeSlot(section, kTripletChords, 0.0, kEighthTriplet);

    CHECK_THAT(section.slots.back().lengthBeats, Catch::Matchers::WithinAbs(kEighthTriplet, analysis::kBeatTolerance));
}

TEST_CASE("moving a chord's start hands the time to the chord before", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar), slot("C", kCommonTimeBar)}};

    moveSlotStart(section, 1, 5.3, kEighthNote);

    CHECK(section.slots == std::vector{slot("Em", 5.5), slot("G", 2.5), slot("C", kCommonTimeBar)});
}

TEST_CASE("a moved start leaves both chords at least one grid step", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar)}};

    moveSlotStart(section, 1, 20.0, kQuarterNote);
    CHECK(section.slots == std::vector{slot("Em", 7.0), slot("G", kQuarterNote)});

    moveSlotStart(section, 1, -3.0, kQuarterNote);
    CHECK(section.slots == std::vector{slot("Em", kQuarterNote), slot("G", 7.0)});
}

TEST_CASE("a moved start keeps the earlier chord at most 256 beats long", "[sketch]")
{
    constexpr double kTwoBars = 2 * kCommonTimeBar;
    Section section{.slots = {slot("Em", kMaxSlotBeats - kCommonTimeBar), slot("G", kTwoBars)}};

    moveSlotStart(section, 1, kMaxSlotBeats + kTwoBars, kQuarterNote);

    CHECK(section.slots == std::vector{slot("Em", kMaxSlotBeats), slot("G", kCommonTimeBar)});
}

TEST_CASE("the first chord's start stays put", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar)}};
    Section section = original;

    moveSlotStart(section, 0, 2.0, kQuarterNote);
    moveSlotStart(section, 1, std::numeric_limits<double>::quiet_NaN(), kQuarterNote);
    moveSlotStart(section, 1, 2.0, 0.0);

    CHECK(section == original);
}

TEST_CASE("slot edits at a missing index change nothing", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar)}};
    Section section = original;

    insertChord(section, 3, sketchChord("C"), kCommonTime);
    insertNoChord(section, 3, kCommonTime);
    deleteSlot(section, 2);
    moveSlot(section, 2, 0);
    moveSlot(section, 0, 2);
    resizeSlot(section, 2, kQuarterNote, kQuarterNote);
    moveSlotStart(section, 2, kQuarterNote, kQuarterNote);

    CHECK(section == original);
}

TEST_CASE("the start past the last slot is the section length", "[sketch]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBar), slot("G", 2.0)}};

    CHECK(section.startBeatsOf(5) == section.lengthBeats());
}

TEST_CASE("deleting a chord in the repeat shortens it", "[sketch]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    deleteSlot(section, 1);

    CHECK(section.slots ==
          std::vector{slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar), slot("D", kCommonTimeBar)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("deleting a chord before the repeat moves it up", "[sketch]")
{
    Section section{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)},
                    .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};

    deleteSlot(section, 0);

    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 1});
}

TEST_CASE("deleting the only chord of a repeat without endings removes it", "[sketch]")
{
    Section section{.slots = {slot("C", kCommonTimeBar), slot("D", kCommonTimeBar)}, .repeat = Repeat{}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{slot("D", kCommonTimeBar)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("deleting the only chord of an ending leaves a rest", "[sketch]")
{
    const Repeat repeat{.endings = {ending(1, {1})}};
    Section section{.slots = {slot("C", kCommonTimeBar), slot("G", 2.0)}, .repeat = repeat};

    deleteSlot(section, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), noChord(2.0)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("deleting the only chord of a body with endings leaves a rest", "[sketch]")
{
    const Repeat repeat{.endings = {ending(1, {1})}};
    Section section{.slots = {slot("C", 2.0), slot("G", kCommonTimeBar)}, .repeat = repeat};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{noChord(2.0), slot("G", kCommonTimeBar)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("deleting the rest left in an ending removes the ending", "[sketch]")
{
    Section section{.slots = {slot("C", kCommonTimeBar), noChord(kCommonTimeBar), slot("D", kCommonTimeBar)},
                    .repeat = Repeat{.endings = {ending(1, {1}), ending(1, {2})}}};

    deleteSlot(section, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), slot("D", kCommonTimeBar)});
    CHECK(section.repeat == Repeat{.endings = {ending(1, {2})}});
}

TEST_CASE("deleting the rest left in the body removes the repeat", "[sketch]")
{
    Section section{.slots = {noChord(kCommonTimeBar), slot("D", kCommonTimeBar)},
                    .repeat = Repeat{.endings = {ending(1, {1})}}};

    deleteSlot(section, 0);

    CHECK(section.slots == std::vector{slot("D", kCommonTimeBar)});
    CHECK_FALSE(section.repeat.has_value());
}

TEST_CASE("a chord inserted at the start sign joins the side it is given", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)},
                           .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};
    Section before = original;
    Section inside = original;

    insertChord(before, 1, sketchChord("Am"), kCommonTime, Joins::Previous);
    insertChord(inside, 1, sketchChord("Am"), kCommonTime, Joins::Next);

    CHECK(before.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
}

TEST_CASE("a chord inserted at the end sign joins the side it is given", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)},
                           .repeat = Repeat{.startSlot = 1, .bodySlotCount = 1}};
    Section inside = original;
    Section after = original;

    insertChord(inside, 2, sketchChord("Am"), kCommonTime, Joins::Previous);
    insertChord(after, 2, sketchChord("Am"), kCommonTime, Joins::Next);

    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
    CHECK(after.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a rest inserted between endings joins the side it is given", "[sketch]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar), slot("D", kCommonTimeBar)},
                           .repeat = Repeat{.endings = {ending(1, {1}), ending(1, {2})}}};
    Section first = original;
    Section second = original;

    insertNoChord(first, 2, kCommonTime, Joins::Previous);
    insertNoChord(second, 2, kCommonTime, Joins::Next);

    CHECK(first.repeat->endings == std::vector{ending(2, {1}), ending(1, {2})});
    CHECK(second.repeat->endings == std::vector{ending(1, {1}), ending(2, {2})});
}

TEST_CASE("moving a chord out of the repeat shortens it", "[sketch]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    moveSlot(section, 1, 3);

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar), slot("D", kCommonTimeBar),
                                       slot("C", kCommonTimeBar)});
    CHECK(section.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("moving a chord into the repeat grows it", "[sketch]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    moveSlot(section, 0, 1);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), slot("Em", kCommonTimeBar), slot("G", kCommonTimeBar),
                                       slot("D", kCommonTimeBar)});
    CHECK(section.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
}

TEST_CASE("moving the only chord of an ending leaves a rest", "[sketch]")
{
    const Repeat repeat{.endings = {ending(1, {1}), ending(1, {2})}};
    Section section{
        .slots = {slot("C", kCommonTimeBar), slot("G", 2.0), slot("D", kCommonTimeBar), slot("B7", kCommonTimeBar)},
        .repeat = repeat};

    CHECK(moveSlot(section, 1, 4));
    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), noChord(2.0), slot("D", kCommonTimeBar),
                                       slot("B7", kCommonTimeBar), slot("G", 2.0)});
    CHECK(section.repeat == repeat);
}

TEST_CASE("dropping a chord on its own place keeps the repeat", "[sketch]")
{
    const Section loneBody{.slots = {slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)},
                           .repeat = Repeat{.endings = {ending(1, {1})}}};
    const Section twoChordBody{.slots = {slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)},
                               .repeat = Repeat{.bodySlotCount = 2}};
    Section first = loneBody;
    Section second = twoChordBody;

    moveSlot(first, 0, 0);
    moveSlot(second, 1, 1, Joins::Previous);

    CHECK(first == loneBody);
    CHECK(second == twoChordBody);
}

TEST_CASE("dropping the only slot of a body or ending on its own place keeps it", "[sketch]")
{
    const Section loneBody{.slots = {slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)}, .repeat = Repeat{}};
    const Section restEnding{.slots = {slot("C", kCommonTimeBar), noChord(kCommonTimeBar), slot("D", kCommonTimeBar)},
                             .repeat = Repeat{.endings = {ending(1, {1}), ending(1, {2})}}};
    Section body = loneBody;
    Section rest = restEnding;

    moveSlot(body, 0, 0);
    moveSlot(rest, 1, 1, Joins::Previous);

    CHECK(body == loneBody);
    CHECK(rest == restEnding);
}

TEST_CASE("dropping a chord past the end sign moves it out of the body", "[sketch]")
{
    Section section{.slots = {slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)},
                    .repeat = Repeat{.bodySlotCount = 2}};

    moveSlot(section, 1, 1, Joins::Next);

    CHECK(section.slots == std::vector{slot("C", kCommonTimeBar), slot("G", kCommonTimeBar)});
    CHECK(section.repeat == Repeat{.bodySlotCount = 1});
}

TEST_CASE("inserting into a full section changes nothing", "[sketch]")
{
    Section section{.slots = std::vector(kMaxSlotsPerSection, slot("Em", kCommonTimeBar))};
    const auto original = section;

    CHECK(isFull(section));
    CHECK_FALSE(insertChord(section, 0, sketchChord("C"), kCommonTime));
    CHECK_FALSE(insertNoChord(section, 0, kCommonTime));
    CHECK(section == original);
}

TEST_CASE("an insert reports that it added a slot", "[sketch]")
{
    Section section;

    CHECK(insertChord(section, 0, sketchChord("Em"), kCommonTime));
    CHECK(insertNoChord(section, 1, kCommonTime));
    CHECK(section.slots.size() == 2);
}

TEST_CASE("a move that would leave a rest in a full section changes nothing", "[sketch]")
{
    auto section = fullWithChordInOnlyEndingSlot();
    const auto original = section;

    CHECK_FALSE(moveSlot(section, 1, 3));
    CHECK(section == original);
}

TEST_CASE("only a chord that would leave a rest in a full section can't move", "[sketch]")
{
    const auto section = fullWithChordInOnlyEndingSlot();

    CHECK_FALSE(canMoveSlot(section, 1));
    CHECK(canMoveSlot(section, 2));
}

TEST_CASE("a resized chord is at most 256 beats long", "[sketch]")
{
    auto section = fourChords();

    resizeSlot(section, 1, kMaxSlotBeats + kCommonTimeBar, kQuarterNote);

    CHECK(section.slots[1].lengthBeats == kMaxSlotBeats);
    CHECK(section.slots[2] == fourChords().slots[2]);
}

TEST_CASE("a chord at the length limit still ends on the grid", "[sketch]")
{
    constexpr double kThreeFourBar = 3.0;
    constexpr double kEightyFiveBars = 85 * kThreeFourBar;
    Section section{.slots = {slot("Em", kThreeFourBar)}};

    resizeSlot(section, 0, kMaxSlotBeats + kThreeFourBar, kThreeFourBar);

    CHECK(section.slots.front().lengthBeats == kEightyFiveBars);
}

TEST_CASE("a new chord is at most 256 beats long", "[sketch]")
{
    constexpr std::int32_t kLongBarNumerator = 65;
    const analysis::Meter longBars{.changes = {{.numerator = kLongBarNumerator, .denominator = 1}}};
    Section section;

    CHECK(insertChord(section, 0, sketchChord("Em"), longBars));
    CHECK(section.slots.front().lengthBeats == kMaxSlotBeats);
}

TEST_CASE("a new chord is not inserted for a bar without length", "[sketch]")
{
    const analysis::Meter emptyBars{.changes = {{.numerator = 0}}};
    Section section;

    CHECK_FALSE(insertNoChord(section, 0, emptyBars));
    CHECK(section.slots.empty());
}

TEST_CASE("a chord without notes is not inserted", "[sketch]")
{
    auto section = fourChords();

    CHECK_FALSE(insertChord(section, 0, SketchChord{}, kCommonTime));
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

TEST_CASE("clearing keeps only the name and id", "[sketch]")
{
    Section section{.name = "Verse",
                    .role = SectionRole::Verse,
                    .moods = {"dark"},
                    .meter = kCommonTime,
                    .slots = {slot("Em", kCommonTimeBar), slot("C", kCommonTimeBar)},
                    .repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 2}};
    REQUIRE_FALSE(isCleared(section));
    const auto id = section.id;

    clearSection(section);

    CHECK(section.id == id);
    CHECK(section == Section{.name = "Verse"});
    CHECK(isCleared(section));
}

TEST_CASE("renaming trims spaces", "[sketch]")
{
    Section section{.name = "Section 2"};

    CHECK(renameSection(section, "  Chorus "));
    CHECK(section.name == "Chorus");
}

TEST_CASE("renaming cuts a long name to the limit in characters", "[sketch]")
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

TEST_CASE("a cut name loses the spaces at its new end", "[sketch]")
{
    const auto name = std::string(kMaxSectionNameLength - 1, 'a') + "  b";

    CHECK(sectionNameFrom(name) == std::string(kMaxSectionNameLength - 1, 'a'));
}

TEST_CASE("an empty name keeps the old one", "[sketch]")
{
    Section section{.name = "Verse"};

    CHECK_FALSE(renameSection(section, "   "));
    CHECK(section.name == "Verse");
}
