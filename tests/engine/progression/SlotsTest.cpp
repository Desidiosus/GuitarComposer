// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"

#include "SessionTestData.h"
#include "engine/theory/time/Beats.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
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

} // namespace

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

    resizeSlots(section, std::vector<std::size_t>{2}, 2, kQuarterNote, kQuarterNote, kCommonTime);
    resizeSlots(section, std::vector<std::size_t>{0, 2}, 2, kQuarterNote, kQuarterNote, kCommonTime);
    moveSlotStart(section, 2, kQuarterNote, kQuarterNote);

    CHECK(section == original);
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

constexpr std::size_t kPastedCount = 2;
constexpr std::size_t kBodySlots = 2;
constexpr std::size_t kLastBodySlot = kBodySlots - 1;
constexpr std::size_t kFirstEndingSlot = 1;
constexpr std::size_t kFirstSlot = 0;
constexpr std::size_t kSecondSlot = 1;
constexpr std::size_t kSectionEnd = 4;

std::vector<ChordSlot> twoChords()
{
    return {slot("A", kCommonTimeBarBeats), slot("B", kCommonTimeBarBeats)};
}

Section sectionWithOneSlotFirstEnding()
{
    return withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1});
}

} // namespace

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

TEST_CASE("a section past bar 64 after a time signature change keeps its chords", "[slots]")
{
    auto section = oneBarChords(kBarsInFullSection);
    const auto original = section;

    CHECK_FALSE(isPastMaxLength(section, kCommonTime));
    CHECK(isPastMaxLength(section, kTwoFour));
    CHECK(isFull(section, kTwoFour));
    resizeSlots(section, kFirstChord, 0, kTwoBars, kQuarterNote, kTwoFour);
    CHECK(section == original);
}

TEST_CASE("only the slots that fit in the beats left are counted", "[slots]")
{
    const std::vector slots{slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("D", kQuarterNote)};

    CHECK(slotCountWithin(slots, kTwoBars) == 2);
    CHECK(slotCountWithin(slots, kCommonTimeBarBeats + kHalfBar) == 1);
}
