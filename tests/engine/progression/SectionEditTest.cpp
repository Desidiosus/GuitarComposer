// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/SectionEdit.h"

#include "MidiPitches.h"
#include "SessionTestData.h"
#include "engine/progression/Slots.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;

Section editedSection(const Section& section, const SectionEdit& edit, const theory::Meter& songMeter = kCommonTime)
{
    auto result = applyEdit(section, edit, songMeter);
    REQUIRE(result.outcome == EditOutcome::Changed);
    return result.section;
}

void checkRejected(const Section& section, const SectionEdit& edit, const theory::Meter& songMeter = kCommonTime)
{
    const auto result = applyEdit(section, edit, songMeter);
    CHECK(result.outcome == EditOutcome::Rejected);
    CHECK(result.section == section);
}

void checkUnchanged(const Section& section, const SectionEdit& edit)
{
    const auto result = applyEdit(section, edit, kCommonTime);
    CHECK(result.outcome == EditOutcome::Unchanged);
    CHECK(result.section == section);
}

Section sectionWithOneBarLeft()
{
    return oneBarChords(kBarsInFullSection - 1);
}

progression::Chord chordWithTooManyNotes()
{
    return {.midiNotes = std::vector(kMaxChordNotes + 1, kC3)};
}

} // namespace

TEST_CASE("a new chord lasts one bar of the song meter", "[section-edit]")
{
    const auto section = editedSection({}, InsertBar{.chord = chordNamed("Em")});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a section's own meter sets the length of a new chord", "[section-edit]")
{
    const Section original{.meter = theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};

    const auto section = editedSection(original, InsertBar{.chord = chordNamed("Em")});

    CHECK(section.slots.front().lengthBeats == 3.0);
}

TEST_CASE("a new chord lasts one bar of the meter where it starts", "[section-edit]")
{
    const theory::Meter meter{.changes = {{.startBeats = 4.0, .numerator = 3, .denominator = 4}}};

    const auto section = editedSection(oneBarChords({"Em"}), InsertBar{.index = 1, .chord = chordNamed("C")}, meter);

    CHECK(section.slots.back() == slot("C", 3.0));
}

TEST_CASE("an inserted rest pushes later chords back by one bar", "[section-edit]")
{
    const Section original{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", 2.0)}};

    const auto section = editedSection(original, InsertBar{.index = 1});

    CHECK(section.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", 2.0)});
}

TEST_CASE("a chord inserted at the start sign joins the segment it is given", "[section-edit]")
{
    const auto original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1});
    const auto chord = chordNamed("Am");

    const auto before =
        editedSection(original, InsertBar{.index = 1, .chord = chord, .segmentSource = SegmentSource::PreviousSlot});
    const auto inside =
        editedSection(original, InsertBar{.index = 1, .chord = chord, .segmentSource = SegmentSource::NextSlot});

    CHECK(before.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
}

TEST_CASE("a chord inserted at the end sign joins the segment it is given", "[section-edit]")
{
    const auto original = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1});
    const auto chord = chordNamed("Am");

    const auto inside =
        editedSection(original, InsertBar{.index = 2, .chord = chord, .segmentSource = SegmentSource::PreviousSlot});
    const auto after =
        editedSection(original, InsertBar{.index = 2, .chord = chord, .segmentSource = SegmentSource::NextSlot});

    CHECK(inside.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
    CHECK(after.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a rest inserted after the first ending joins the segment it is given", "[section-edit]")
{
    const auto original = withRepeat(fourChords(), {.firstEndingSlotCount = 1});

    const auto inFirstEnding =
        editedSection(original, InsertBar{.index = 2, .segmentSource = SegmentSource::PreviousSlot});
    const auto inLastEnding = editedSection(original, InsertBar{.index = 2, .segmentSource = SegmentSource::NextSlot});

    CHECK(inFirstEnding.repeat == Repeat{.firstEndingSlotCount = 2});
    CHECK(inLastEnding.repeat == Repeat{.firstEndingSlotCount = 1});
}

TEST_CASE("a bar inserted into a repeat that ends inside a bar adds no rest", "[section-edit]")
{
    const auto original = withRepeat({.slots = {slot("Em", kQuarterNote), slot("C", kCommonTimeBarBeats)}}, {});

    const auto section = editedSection(original, InsertBar{.index = 0, .chord = chordNamed("G")});

    CHECK(section.slots ==
          std::vector{slot("G", kCommonTimeBarBeats), slot("Em", kQuarterNote), slot("C", kCommonTimeBarBeats)});
    CHECK(section.repeat == Repeat{.bodySlotCount = 2});
}

TEST_CASE("a bar that would pass bar 64 is rejected", "[section-edit]")
{
    auto oneBeatLeft = fullSection();
    oneBeatLeft.slots.pop_back();

    for (const auto& section : {fullSection(), oneBeatLeft})
    {
        CHECK_FALSE(canInsertBar(section, 0, kCommonTime));
        checkRejected(section, InsertBar{.chord = chordNamed("C")});
        checkRejected(section, InsertBar{});
    }
}

TEST_CASE("a new chord can end at bar 64", "[section-edit]")
{
    const auto original = sectionWithOneBarLeft();

    CHECK(canInsertBar(original, original.slots.size(), kCommonTime));
    CHECK(isFull(editedSection(original, InsertBar{.index = original.slots.size(), .chord = chordNamed("C")}),
                 kCommonTime));
}

TEST_CASE("a repeat's bars count once", "[section-edit]")
{
    const auto original = withRepeat(sectionWithOneBarLeft(), {.passCount = kMaxPassCount});

    CHECK(isFull(editedSection(original, InsertBar{}), kCommonTime));
}

TEST_CASE("a new chord is at most 256 beats long", "[section-edit]")
{
    constexpr std::int32_t kLongBarNumerator = 65;
    const theory::Meter longBars{.changes = {{.numerator = kLongBarNumerator, .denominator = 1}}};

    const auto section = editedSection({}, InsertBar{.chord = chordNamed("Em")}, longBars);

    CHECK(section.slots.front().lengthBeats == kMaxSlotBeats);
}

TEST_CASE("a bar without length is rejected", "[section-edit]")
{
    checkRejected({}, InsertBar{}, theory::Meter{.changes = {{.numerator = 0}}});
}

TEST_CASE("a chord that can't be played is rejected", "[section-edit]")
{
    for (const auto& chord : {progression::Chord{}, chordWithTooManyNotes()})
    {
        checkRejected(fourChords(), InsertBar{.chord = chord});
        checkRejected(fourChords(), ReplaceChord{.chord = chord});
    }
}

TEST_CASE("inserting or replacing at a missing slot is rejected", "[section-edit]")
{
    const auto section = fourChords();
    const auto slotCount = section.slots.size();

    checkRejected(section, InsertBar{.index = slotCount + 1, .chord = chordNamed("Am")});
    checkRejected(section, ReplaceChord{.index = slotCount, .chord = chordNamed("Am")});
}

TEST_CASE("a replaced chord keeps its length", "[section-edit]")
{
    const Section original{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kTwoBars)}};

    CHECK(editedSection(original, ReplaceChord{.index = 1, .chord = chordNamed("Am")}).slots ==
          std::vector{slot("C", kCommonTimeBarBeats), slot("Am", kTwoBars)});
    CHECK(editedSection(original, ReplaceChord{.index = 1}).slots ==
          std::vector{slot("C", kCommonTimeBarBeats), noChord(kTwoBars)});
}

TEST_CASE("replacing a chord with the same chord changes nothing", "[section-edit]")
{
    checkUnchanged(fourChords(), ReplaceChord{.index = 0, .chord = chordNamed("Em")});
}

TEST_CASE("a section past bar 64 still takes edits that add no length", "[section-edit]")
{
    const auto section = oneBarChords(kBarsInFullSection);
    REQUIRE(isPastMaxLength(section, kTwoFour));

    CHECK(applyEdit(section, ReplaceChord{.index = 1, .chord = chordNamed("C")}, kTwoFour).outcome ==
          EditOutcome::Changed);
    checkRejected(section, InsertBar{}, kTwoFour);
}
