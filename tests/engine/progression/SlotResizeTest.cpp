// SPDX-License-Identifier: GPL-3.0-or-later
#include "SectionEditHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"
#include "engine/theory/time/Beats.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <limits>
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
constexpr double kEighthTriplet = 1.0 / 3.0;
constexpr double kHalfBar = 2.0;
constexpr double kNotANumber = std::numeric_limits<double>::quiet_NaN();
constexpr double kInfinity = std::numeric_limits<double>::infinity();
const theory::Meter kEightFour{.changes = {{.numerator = 8}}};

ResizeSlots resizeSlot(const std::size_t index, const double endBeats, const double gridStepBeats)
{
    return {.indices = {index}, .draggedIndex = index, .endBeats = endBeats, .gridStepBeats = gridStepBeats};
}

MoveSlotStart moveSecondStart(const double startBeats, const double gridStepBeats)
{
    return {.index = 1, .startBeats = startBeats, .gridStepBeats = gridStepBeats};
}

} // namespace

TEST_CASE("resizing snaps the chord's end to the grid", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};

    const auto section = editedSection(original, resizeSlot(0, 2.3, kEighthNote));

    CHECK(section.slots == std::vector{slot("Em", 2.5), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("a resized chord keeps at least one grid step", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats)}};

    CHECK(editedSection(original, resizeSlot(0, 0.1, kQuarterNote)).slots == std::vector{slot("Em", kQuarterNote)});
    CHECK(editedSection(original, resizeSlot(0, -3.0, kQuarterNote)).slots == std::vector{slot("Em", kQuarterNote)});
}

TEST_CASE("grid lines count from the section start", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", 1.5), slot("G", kCommonTimeBarBeats)}};

    CHECK(editedSection(original, resizeSlot(1, 3.7, kQuarterNote)).slots.back().lengthBeats == 2.5);
    CHECK(editedSection(original, resizeSlot(1, 1.6, kQuarterNote)).slots.back().lengthBeats == 1.5);
}

TEST_CASE("a chord starting just before a grid line keeps one grid step", "[slot-resize]")
{
    constexpr double kOneTick = 1.0 / 960.0;
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats - kOneTick), slot("G", kCommonTimeBarBeats)}};

    const auto section = editedSection(original, resizeSlot(1, kCommonTimeBarBeats - kOneTick, kSixteenthNote));

    CHECK(section.slots.back().lengthBeats >= kSixteenthNote);
    CHECK_THAT(section.lengthBeats(),
               Catch::Matchers::WithinAbs(kCommonTimeBarBeats + kSixteenthNote, theory::kBeatTolerance));
}

TEST_CASE("an end halfway between grid lines snaps to the later line", "[slot-resize]")
{
    constexpr double kOneAndAHalfSteps = 1.5 * kEighthTriplet;
    const Section original{
        .slots = {slot("Em", kEighthTriplet), slot("C", kEighthTriplet), slot("G", kCommonTimeBarBeats)}};

    const auto section = editedSection(original, resizeSlot(2, 2 * kEighthTriplet + kOneAndAHalfSteps, kEighthTriplet));

    CHECK_THAT(section.slots.back().lengthBeats,
               Catch::Matchers::WithinAbs(2 * kEighthTriplet, theory::kBeatTolerance));
}

TEST_CASE("triplet grid lines can still be snapped to after several chords", "[slot-resize]")
{
    constexpr std::size_t kTripletChords = 7;
    Section original{.slots = std::vector(kTripletChords, slot("Em", kEighthTriplet))};
    original.slots.push_back(slot("G", kCommonTimeBarBeats));

    const auto section =
        editedSection(original, resizeSlot(kTripletChords, kTripletChords * kEighthTriplet, kEighthTriplet));

    CHECK_THAT(section.slots.back().lengthBeats, Catch::Matchers::WithinAbs(kEighthTriplet, theory::kBeatTolerance));
}

TEST_CASE("a resize with an invalid end or grid step is rejected", "[slot-resize]")
{
    const auto section = fourChords();

    checkRejected(section, resizeSlot(0, kNotANumber, kQuarterNote));
    checkRejected(section, resizeSlot(0, kInfinity, kQuarterNote));
    checkRejected(section, resizeSlot(0, kHalfBar, 0.0));
    checkRejected(section, resizeSlot(0, kHalfBar, -kQuarterNote));
    checkRejected(section, resizeSlot(0, kHalfBar, kNotANumber));
}

TEST_CASE("resizing a missing slot is rejected", "[slot-resize]")
{
    const auto section = oneBarChords({"Em", "G"});

    checkRejected(section, resizeSlot(2, kQuarterNote, kQuarterNote));
    checkRejected(
        section,
        ResizeSlots{.indices = {0, 2}, .draggedIndex = 2, .endBeats = kQuarterNote, .gridStepBeats = kQuarterNote});
    checkRejected(section, MoveSlotStart{.index = 2, .startBeats = kQuarterNote, .gridStepBeats = kQuarterNote});
}

TEST_CASE("a resized chord is at most 256 beats long", "[slot-resize]")
{
    const auto section = editedSection(fourChords(), resizeSlot(1, kMaxSlotBeats + kTwoBars, kQuarterNote), kEightFour);

    CHECK(section.slots[1].lengthBeats == kMaxSlotBeats);
    CHECK(section.slots[2] == fourChords().slots[2]);
}

TEST_CASE("a chord at the length limit still ends on the grid", "[slot-resize]")
{
    constexpr double kThreeFourBar = 3.0;
    constexpr double kEightyFiveBars = 85 * kThreeFourBar;
    const Section original{.slots = {slot("Em", kThreeFourBar)}};

    const auto section = editedSection(original, resizeSlot(0, kMaxSlotBeats + kThreeFourBar, kThreeFourBar));

    CHECK(section.slots.front().lengthBeats == kEightyFiveBars);
}

TEST_CASE("a resized chord ends at bar 64 at the latest", "[slot-resize]")
{
    const auto section = editedSection(oneBarChords(kBarsInFullSection - 1),
                                       resizeSlot(0, kTwoBars + kCommonTimeBarBeats, kQuarterNote));

    CHECK(section.slots.front().lengthBeats == kTwoBars);
    CHECK(isFull(section, kCommonTime));
}

TEST_CASE("lengthening a chord in a full section never shortens it", "[slot-resize]")
{
    auto section = oneBarChords(kBarsInFullSection - 1);
    section.slots.insert(section.slots.begin(), {slot("Em", 1.5), slot("C", 2.5)});

    checkUnchanged(section, resizeSlot(0, kHalfBar, kQuarterNote));
}

TEST_CASE("resizing several chords changes each by the same number of beats", "[slot-resize]")
{
    const auto section = editedSection(
        unevenChords(),
        ResizeSlots{.indices = {0, 2}, .draggedIndex = 2, .endBeats = 9.0, .gridStepBeats = kQuarterNote});

    CHECK(section.slots ==
          std::vector{slot("Em", 5.0), slot("C", kHalfBar), slot("G", 3.0), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("several chords change by as much as the snapped end moves", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", 1.5), slot("C", kHalfBar)}};

    const auto section = editedSection(
        original, ResizeSlots{.indices = {0, 1}, .draggedIndex = 0, .endBeats = 2.6, .gridStepBeats = kQuarterNote});

    CHECK(section.slots == std::vector{slot("Em", 3.0), slot("C", 3.5)});
}

TEST_CASE("several chords stop getting shorter when the shortest is one grid step", "[slot-resize]")
{
    const auto section = editedSection(
        unevenChords(),
        ResizeSlots{.indices = {0, 1}, .draggedIndex = 1, .endBeats = kHalfBar, .gridStepBeats = kQuarterNote});

    CHECK(section.slots ==
          std::vector{slot("Em", 3.0), slot("C", kQuarterNote), slot("G", kHalfBar), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("shortening several chords changes nothing if one is under a grid step", "[slot-resize]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kSixteenthNote)}};

    checkUnchanged(section,
                   ResizeSlots{.indices = {0, 1}, .draggedIndex = 0, .endBeats = 3.0, .gridStepBeats = kEighthNote});
}

TEST_CASE("several chords stop getting longer when the longest is 256 beats", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", kMaxSlotBeats - kQuarterNote), slot("C", kCommonTimeBarBeats)}};
    const ResizeSlots edit{
        .indices = {0, 1}, .draggedIndex = 1, .endBeats = kMaxSlotBeats + kTwoBars, .gridStepBeats = kQuarterNote};

    CHECK(editedSection(original, edit, kEightFour).slots == std::vector{slot("Em", kMaxSlotBeats), slot("C", 5.0)});
}

TEST_CASE("several chords stop getting longer together at bar 64", "[slot-resize]")
{
    const auto section = editedSection(
        oneBarChords(kBarsInFullSection - 1),
        ResizeSlots{.indices = {0, 1, 2}, .draggedIndex = 2, .endBeats = 20.0, .gridStepBeats = kQuarterNote});

    const std::vector resized(section.slots.begin(), section.slots.begin() + 3);
    CHECK(resized == std::vector(3, slot("Em", 5.0)));
    CHECK(beatsLeft(section, kCommonTime) == kQuarterNote);
}

TEST_CASE("chords in a section past bar 64 can only get shorter", "[slot-resize]")
{
    const auto original = oneBarChords(kBarsInFullSection);
    ResizeSlots edit{.indices = {0, 1}, .draggedIndex = 1, .endBeats = 9.0, .gridStepBeats = kQuarterNote};

    CHECK(applyEdit(original, edit, kTwoFour).outcome == EditOutcome::Unchanged);

    edit.endBeats = 7.0;
    const auto section = editedSection(original, edit, kTwoFour);
    CHECK(section.slots[0].lengthBeats == 3.0);
    CHECK(section.slots[1].lengthBeats == 3.0);
}

TEST_CASE("moving a chord's start hands the time to the chord before", "[slot-resize]")
{
    const auto section = editedSection(oneBarChords({"Em", "G", "C"}), moveSecondStart(5.3, kEighthNote));

    CHECK(section.slots == std::vector{slot("Em", 5.5), slot("G", 2.5), slot("C", kCommonTimeBarBeats)});
}

TEST_CASE("a moved start leaves both chords at least one grid step", "[slot-resize]")
{
    const auto original = oneBarChords({"Em", "G"});

    CHECK(editedSection(original, moveSecondStart(20.0, kQuarterNote)).slots ==
          std::vector{slot("Em", 7.0), slot("G", kQuarterNote)});
    CHECK(editedSection(original, moveSecondStart(-3.0, kQuarterNote)).slots ==
          std::vector{slot("Em", kQuarterNote), slot("G", 7.0)});
}

TEST_CASE("a chord's start moved left never ends up further right", "[slot-resize]")
{
    const Section section{.slots = {slot("Em", kSixteenthNote), slot("G", kCommonTimeBarBeats)}};

    checkUnchanged(section, moveSecondStart(-1.0, kQuarterNote));
}

TEST_CASE("a chord's start moved right never ends up further left", "[slot-resize]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", kSixteenthNote)}};

    checkUnchanged(section, moveSecondStart(6.0, kQuarterNote));
}

TEST_CASE("a moved start keeps the earlier chord at most 256 beats long", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", kMaxSlotBeats - kCommonTimeBarBeats), slot("G", kTwoBars)}};

    CHECK(editedSection(original, moveSecondStart(kMaxSlotBeats + kTwoBars, kQuarterNote), kEightFour).slots ==
          std::vector{slot("Em", kMaxSlotBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("a chord whose start moves left is at most 256 beats long", "[slot-resize]")
{
    const Section original{.slots = {slot("Em", kTwoBars), slot("G", kMaxSlotBeats - kCommonTimeBarBeats)}};

    CHECK(editedSection(original, moveSecondStart(kQuarterNote, kQuarterNote), kEightFour).slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kMaxSlotBeats)});
}

TEST_CASE("a start can be moved in a section past bar 64", "[slot-resize]")
{
    const auto section =
        editedSection(oneBarChords(kBarsInFullSection), moveSecondStart(kHalfBar, kQuarterNote), kTwoFour);

    CHECK(section.slots[0].lengthBeats == kHalfBar);
    CHECK(section.slots[1].lengthBeats == kCommonTimeBarBeats + kHalfBar);
}

TEST_CASE("moving the first chord's start is rejected", "[slot-resize]")
{
    checkRejected(fourChords(), MoveSlotStart{.index = 0, .startBeats = kHalfBar, .gridStepBeats = kQuarterNote});
}

TEST_CASE("a start move with an invalid start or grid step is rejected", "[slot-resize]")
{
    checkRejected(fourChords(), moveSecondStart(kNotANumber, kQuarterNote));
    checkRejected(fourChords(), moveSecondStart(kHalfBar, 0.0));
}

TEST_CASE("a drag in a section past bar 64 can give a chord its length back", "[slot-resize]")
{
    const auto sectionBeforeResize = oneBarChords(kBarsInFullSection);
    auto section = sectionBeforeResize;
    const auto dragTo = [&](const double endBeats)
    { applyResize(section, sectionBeforeResize, resizeSlot(0, endBeats, kQuarterNote), kTwoFour); };

    dragTo(kHalfBar);
    CHECK(section.slots.front() == slot("Em", kHalfBar));
    dragTo(kCommonTimeBarBeats);
    CHECK(section == sectionBeforeResize);
}

TEST_CASE("a drag changes the lengths and leaves the section's chords alone", "[slot-resize]")
{
    const auto sectionBeforeResize = fourChords();
    auto section = sectionBeforeResize;
    section.slots.front() = slot("Bm", section.slots.front().lengthBeats);

    applyResize(section, sectionBeforeResize, resizeSlot(0, kHalfBar, kQuarterNote), kCommonTime);

    CHECK(section.slots.front() == slot("Bm", kHalfBar));
}
