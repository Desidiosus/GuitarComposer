// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/SectionEdit.h"

#include "MidiPitches.h"
#include "SectionEditHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/Repeat.h"
#include "engine/progression/Slots.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <variant>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;
constexpr double kHalfBar = 2.0;
constexpr double kDoubled = 2.0;
constexpr double kHalved = 0.5;

Section sectionWithOneBarLeft()
{
    return oneBarChords(kBarsInFullSection - 1);
}

progression::Chord chordWithTooManyNotes()
{
    return {.midiNotes = std::vector(kMaxChordNotes + 1, kC3)};
}

InsertSlots pasteAfter(const Section& section, const std::optional<std::size_t> lastSelected)
{
    return {.slots = oneBarChords({"A", "B"}).slots, .target = pastePoint(section, lastSelected)};
}

std::vector<SectionEdit> oneOfEachEdit()
{
    const auto twoChords = oneBarChords({"Am", "F"}).slots;
    return {InsertBar{.index = 1},
            InsertChords{.chords = {chordNamed("Am"), chordNamed("F")}, .target = {.index = 1}},
            InsertSlots{.slots = twoChords, .target = {.index = 1}},
            ReplaceChord{.index = 1, .chord = chordNamed("Am")},
            DeleteSlots{{1}},
            CutSlots{{1}},
            MultiplySlotLengths{.indices = {1}, .factor = kDoubled},
            ResizeSlots{.indices = {0}, .endBeats = kTwoBars, .gridStepBeats = kQuarterNote},
            MoveSlotStart{.index = 1, .startBeats = kHalfBar, .gridStepBeats = kQuarterNote},
            MoveSlots{.indices = {1}, .target = {.index = kBarsInFullSection}},
            CopySlots{.indices = {1}, .target = {.index = 0}},
            MoveSlotOnto{.index = 1, .replacedIndex = 0},
            CopySlotOnto{.index = 1, .replacedIndex = 0},
            AddRepeat{},
            RemoveRepeat{},
            AddEndings{.firstSelected = 2},
            RemoveEndings{},
            MoveRepeatStart{.index = 0},
            MoveRepeatEnd{.index = 4},
            SetPassCount{.passCount = kMaxPassCount}};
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

TEST_CASE("inserted chords go in one bar each in the order given", "[section-edit]")
{
    const Section section{.slots = {slot("C", kTwoBars), slot("G", kCommonTimeBarBeats)}};
    const InsertChords edit{.chords = {chordNamed("Am"), chordNamed("F")}, .target = {.index = 1}};

    CHECK(editedSection(section, edit).slots == std::vector{slot("C", kTwoBars), slot("Am", kCommonTimeBarBeats),
                                                            slot("F", kCommonTimeBarBeats),
                                                            slot("G", kCommonTimeBarBeats)});
    CHECK(applyEdit(section, edit, kCommonTime).changes.insertedSlots == SlotRange{.first = 1, .count = 2});
}

TEST_CASE("inserted chords each last one bar of the section's meter where they start", "[section-edit]")
{
    const Section original{
        .meter = theory::Meter{.changes = {{.startBeats = kCommonTimeBarBeats, .numerator = 3, .denominator = 4}}}};
    const InsertChords edit{.chords = {chordNamed("Am"), chordNamed("F")}};

    const auto section = editedSection(original, edit, kTwoFour);

    CHECK(section.slots == std::vector{slot("Am", kCommonTimeBarBeats), slot("F", 3.0)});
}

TEST_CASE("chords inserted before the end sign all go inside the repeat", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const InsertChords edit{.chords = {chordNamed("Am"), chordNamed("F")},
                            .target = {.index = 3, .segmentSource = SegmentSource::PreviousSlot}};

    const auto edited = editedSection(section, edit);

    CHECK(edited.slots == oneBarChords({"Em", "C", "G", "Am", "F", "D"}).slots);
    CHECK(edited.repeat == Repeat{.startSlot = 1, .bodySlotCount = 4});
}

TEST_CASE("inserted chords that don't fit are left out from the end", "[section-edit]")
{
    const auto section = sectionWithOneBarLeft();
    const InsertChords edit{.chords = {chordNamed("Am"), chordNamed("F")}};

    CHECK(editedSection(section, edit).slots.front().chord == chordNamed("Am"));
    const auto changes = applyEdit(section, edit, kCommonTime).changes;
    CHECK(changes.insertedSlots == SlotRange{.first = 0, .count = 1});
    CHECK(changes.leftOutCount == 1);
    checkRejected(fullSection(), edit);
}

TEST_CASE("one chord with too many notes rejects all inserted chords", "[section-edit]")
{
    checkRejected(fourChords(), InsertChords{.chords = {chordNamed("Am"), chordWithTooManyNotes()}});
}

TEST_CASE("chords pasted after a repeat body's last chord join the body", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});

    const auto edited = editedSection(section, pasteAfter(section, 1));

    CHECK(edited.slots == oneBarChords({"Em", "C", "A", "B", "G", "D"}).slots);
    CHECK(edited.repeat == Repeat{.startSlot = 0, .bodySlotCount = 4});
}

TEST_CASE("chords pasted after a chord in the first ending join the ending", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 1, .firstEndingSlotCount = 1});

    const auto edited = editedSection(section, pasteAfter(section, 1));

    CHECK(edited.slots == oneBarChords({"Em", "C", "A", "B", "G", "D"}).slots);
    CHECK(edited.repeat == Repeat{.bodySlotCount = 1, .firstEndingSlotCount = 3});
}

TEST_CASE("chords pasted with nothing selected go after everything", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 3, .firstEndingSlotCount = 1});

    const auto edited = editedSection(section, pasteAfter(section, std::nullopt));

    CHECK(edited.slots == oneBarChords({"Em", "C", "G", "D", "A", "B"}).slots);
    CHECK(edited.repeat == section.repeat);
}

TEST_CASE("inserted chords and rests keep their lengths", "[section-edit]")
{
    const InsertSlots edit{.slots = {slot("A", kQuarterNote), noChord(kHalfBar)}, .target = {.index = 1}};

    CHECK(editedSection(oneBarChords({"Em", "C"}), edit).slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("A", kQuarterNote), noChord(kHalfBar),
                      slot("C", kCommonTimeBarBeats)});
}

TEST_CASE("chords and rests past bar 64 are left out from the end", "[section-edit]")
{
    const auto section = sectionWithOneBarLeft();
    const InsertSlots edit{.slots = {slot("A", kHalfBar), slot("B", kCommonTimeBarBeats), noChord(kQuarterNote)}};

    const auto edited = editedSection(section, edit);

    CHECK(edited.slots.size() == section.slots.size() + 1);
    CHECK(edited.slots.front() == slot("A", kHalfBar));
    const auto changes = applyEdit(section, edit, kCommonTime).changes;
    CHECK(changes.insertedSlots == SlotRange{.first = 0, .count = 1});
    CHECK(changes.leftOutCount == 2);
}

TEST_CASE("inserted chords that end exactly at bar 64 all go in", "[section-edit]")
{
    const auto section = sectionWithOneBarLeft();
    const InsertSlots edit{.slots = {slot("A", kHalfBar), slot("B", kHalfBar)}};

    CHECK(isFull(editedSection(section, edit), kCommonTime));
    CHECK(applyEdit(section, edit, kCommonTime).changes.leftOutCount == 0);
}

TEST_CASE("inserting chords is rejected when the first one doesn't fit", "[section-edit]")
{
    const InsertSlots edit{.slots = {slot("A", kTwoBars), slot("B", kQuarterNote)}};

    checkRejected(sectionWithOneBarLeft(), edit);
    checkRejected(fullSection(), edit);
    checkRejected(oneBarChords(kBarsInFullSection), edit, kTwoFour);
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

TEST_CASE("deleting a chord closes the gap", "[section-edit]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", 2.0)}};

    const auto edited = editedSection(section, DeleteSlots{{0}});

    CHECK(edited.slots == std::vector{noChord(kCommonTimeBarBeats), slot("G", 2.0)});
    CHECK(edited.startBeatsOf(1) == 4.0);
}

TEST_CASE("deleting a chord in the repeat shortens it", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2});

    const auto edited = editedSection(section, DeleteSlots{{1}});

    CHECK(edited.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(edited.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("deleting a chord before the repeat moves it up", "[section-edit]")
{
    const auto section = withRepeat(oneBarChords({"Em", "C", "G"}), {.startSlot = 1, .bodySlotCount = 1});

    const auto edited = editedSection(section, DeleteSlots{{0}});

    CHECK(edited.repeat == Repeat{.startSlot = 0, .bodySlotCount = 1});
}

TEST_CASE("deleting the only chord of a repeat without endings removes it", "[section-edit]")
{
    const auto section = withRepeat(oneBarChords({"C", "D"}), {});

    const auto edited = editedSection(section, DeleteSlots{{0}});

    CHECK(edited.slots == std::vector{slot("D", kCommonTimeBarBeats)});
    CHECK_FALSE(edited.repeat.has_value());
}

TEST_CASE("deleting the only chord of an ending leaves a rest", "[section-edit]")
{
    const Repeat repeat{.firstEndingSlotCount = 1};
    const Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", 2.0)}, .repeat = repeat};

    const auto edited = editedSection(section, DeleteSlots{{1}});

    CHECK(edited.slots == std::vector{slot("C", kCommonTimeBarBeats), noChord(2.0)});
    CHECK(edited.repeat == repeat);
}

TEST_CASE("deleting the only chord of a body with endings leaves a rest", "[section-edit]")
{
    const Repeat repeat{.firstEndingSlotCount = 1};
    const Section section{.slots = {slot("C", 2.0), slot("G", kCommonTimeBarBeats)}, .repeat = repeat};

    const auto edited = editedSection(section, DeleteSlots{{0}});

    CHECK(edited.slots == std::vector{noChord(2.0), slot("G", kCommonTimeBarBeats)});
    CHECK(edited.repeat == repeat);
}

TEST_CASE("deleting the rest left in the first ending removes the endings", "[section-edit]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.firstEndingSlotCount = 1}};

    const auto edited = editedSection(section, DeleteSlots{{1}});

    CHECK(edited.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(edited.repeat == Repeat{});
}

TEST_CASE("deleting the rest left in the body removes the repeat", "[section-edit]")
{
    const Section section{.slots = {noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)},
                          .repeat = Repeat{.firstEndingSlotCount = 1}};

    const auto edited = editedSection(section, DeleteSlots{{0}});

    CHECK(edited.slots == std::vector{slot("D", kCommonTimeBarBeats)});
    CHECK_FALSE(edited.repeat.has_value());
}

TEST_CASE("deleting several chords closes every gap", "[section-edit]")
{
    const auto section = fourChords();

    const auto edited = editedSection(section, DeleteSlots{{0, 2}});

    CHECK(edited.slots == std::vector{slot("C", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("deleting an ending's only chord among several leaves a rest", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.firstEndingSlotCount = 1});

    const auto edited = editedSection(section, DeleteSlots{{1, 2}});

    CHECK(edited.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)});
    CHECK(edited.repeat->firstEndingSlotCount == 1);
}

TEST_CASE("cutting chords leaves rests of the same length", "[section-edit]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar)}};

    const auto edited = editedSection(section, CutSlots{{0, 1}});

    CHECK(edited.slots == std::vector{noChord(kCommonTimeBarBeats), noChord(kHalfBar), slot("G", kHalfBar)});
}

TEST_CASE("cut chords at the end of the section are removed", "[section-edit]")
{
    const auto section = fourChords();

    const auto edited = editedSection(section, CutSlots{{1, 3}});

    CHECK(edited.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("a cut keeps a rest that was already at the end", "[section-edit]")
{
    const Section section{
        .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}};

    const auto edited = editedSection(section, CutSlots{{1}});

    CHECK(edited.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
}

TEST_CASE("a cut keeps the bars before an ending chord that stays a rest", "[section-edit]")
{
    const auto section = withRepeat(oneBarChords({"Em", "C", "G"}), {.bodySlotCount = 2, .firstEndingSlotCount = 1});

    const auto edited = editedSection(section, CutSlots{{1, 2}});

    CHECK(edited.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(edited.repeat == section.repeat);
}

TEST_CASE("cutting the last bar of a repeat leaves the repeat", "[section-edit]")
{
    const Repeat oneBarRepeat{.startSlot = 1, .bodySlotCount = 1, .passCount = 4};
    const auto section = withRepeat(oneBarChords({"Em", "C"}), oneBarRepeat);

    const auto edited = editedSection(section, CutSlots{{1}});

    CHECK(edited.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)});
    CHECK(edited.repeat == oneBarRepeat);
}

TEST_CASE("deleting or cutting missing slots changes nothing", "[section-edit]")
{
    const auto section = fourChords();

    checkUnchanged(section, DeleteSlots{{section.slots.size()}});
    checkUnchanged(section, CutSlots{{section.slots.size()}});
}

TEST_CASE("cutting a rest at the end of an ending changes nothing", "[section-edit]")
{
    const auto section = withRepeat({.slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}},
                                    {.firstEndingSlotCount = 1});

    checkUnchanged(section, CutSlots{{1}});
}

TEST_CASE("an inserted bar moves the slots after it", "[section-edit]")
{
    CHECK(indicesAfterEdit(fourChords(), InsertBar{.index = 2}) == IndicesAfterEdit{0, 1, 3, 4});
}

TEST_CASE("a chord replaced with the same chord still counts as replaced", "[section-edit]")
{
    const ReplaceChord edit{.index = 1, .chord = chordNamed("C")};

    checkUnchanged(fourChords(), edit);
    CHECK(applyEdit(fourChords(), edit, kCommonTime).changes.insertedSlots == SlotRange{.first = 1, .count = 1});
    CHECK(indicesAfterEdit(fourChords(), edit) == IndicesAfterEdit{0, std::nullopt, 2, 3});
}

TEST_CASE("deleted slots have no index after the edit", "[section-edit]")
{
    CHECK(indicesAfterEdit(fourChords(), DeleteSlots{{0, 2}}) == IndicesAfterEdit{std::nullopt, 0, std::nullopt, 1});
}

TEST_CASE("only the slots a cut removes from the end lose their index", "[section-edit]")
{
    CHECK(indicesAfterEdit(fourChords(), CutSlots{{0, 2, 3}}) == IndicesAfterEdit{0, 1, std::nullopt, std::nullopt});
}

TEST_CASE("doubling chords doubles each length", "[section-edit]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar)}};

    const auto edited = editedSection(section, MultiplySlotLengths{.indices = {1, 2}, .factor = kDoubled});

    CHECK(edited.slots ==
          std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)});
}

TEST_CASE("halving is rejected below the shortest length", "[section-edit]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar)}};
    MultiplySlotLengths halving{.indices = {0, 1}, .factor = kHalved, .minSlotBeats = kQuarterNote};

    CHECK(editedSection(section, halving).slots == std::vector{slot("Em", kHalfBar), slot("C", kQuarterNote)});
    halving.minSlotBeats = kHalfBar;
    checkRejected(section, halving);
}

TEST_CASE("doubling a chord past 256 beats is rejected", "[section-edit]")
{
    const theory::Meter sixteenFour{.changes = {{.numerator = 16}}};
    const Section section{.slots = {slot("Em", kMaxSlotBeats), slot("C", kCommonTimeBarBeats)}};

    checkRejected(section, MultiplySlotLengths{.indices = {0}, .factor = kDoubled}, sixteenFour);
    CHECK(editedSection(section, MultiplySlotLengths{.indices = {1}, .factor = kDoubled}, sixteenFour).slots.back() ==
          slot("C", kTwoBars));
}

TEST_CASE("doubling chords past bar 64 is rejected", "[section-edit]")
{
    const auto section = sectionWithOneBarLeft();

    CHECK(isFull(editedSection(section, MultiplySlotLengths{.indices = {0}, .factor = kDoubled}), kCommonTime));
    checkRejected(section, MultiplySlotLengths{.indices = {0, 1}, .factor = kDoubled});
}

TEST_CASE("halving a chord before the repeat leaves the start sign inside a bar", "[section-edit]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 1};
    const auto section = withRepeat({.slots = {slot("Em", kHalfBar), slot("C", kCommonTimeBarBeats)}}, repeat);

    const auto halved = editedSection(section, MultiplySlotLengths{.indices = {0}, .factor = kHalved});

    CHECK(halved.slots == std::vector{slot("Em", kQuarterNote), slot("C", kCommonTimeBarBeats)});
    CHECK(halved.repeat == repeat);
}

TEST_CASE("changing the lengths of no chords changes nothing", "[section-edit]")
{
    checkUnchanged(fourChords(), MultiplySlotLengths{.factor = kDoubled});
}

TEST_CASE("changing the pass count keeps the endings", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 2, .passCount = 4, .firstEndingSlotCount = 1});

    for (const auto passCount : {kMinPassCount, kMaxPassCount})
    {
        CHECK(editedSection(section, SetPassCount{passCount}).repeat ==
              Repeat{.bodySlotCount = 2, .passCount = passCount, .firstEndingSlotCount = 1});
    }
}

TEST_CASE("a pass count below two or above sixteen is rejected", "[section-edit]")
{
    const auto section = withRepeat(fourChords(), {.passCount = 4});

    checkRejected(section, SetPassCount{kMinPassCount - 1});
    checkRejected(section, SetPassCount{kMaxPassCount + 1});
}

TEST_CASE("setting the pass count a repeat already has changes nothing", "[section-edit]")
{
    checkUnchanged(withRepeat(fourChords(), {.passCount = 4}), SetPassCount{4});
}

TEST_CASE("a pass count without a repeat is rejected", "[section-edit]")
{
    checkRejected(fourChords(), SetPassCount{kMaxPassCount});
}

TEST_CASE("a section past bar 64 still takes edits that add no length", "[section-edit]")
{
    auto section = oneBarChords(kBarsInFullSection);
    section.slots.front() = slot("G", kCommonTimeBarBeats);
    REQUIRE(isPastMaxLength(section, kTwoFour));

    CHECK(applyEdit(section, ReplaceChord{.index = 1, .chord = chordNamed("C")}, kTwoFour).outcome ==
          EditOutcome::Changed);
    CHECK(applyEdit(section, DeleteSlots{{0}}, kTwoFour).outcome == EditOutcome::Changed);
    CHECK(applyEdit(section, MultiplySlotLengths{.indices = {0}, .factor = kHalved}, kTwoFour).outcome ==
          EditOutcome::Changed);
    CHECK(applyEdit(section, MoveSlots{.indices = {0}, .target = {.index = 2}}, kTwoFour).outcome ==
          EditOutcome::Changed);
    checkRejected(section, InsertBar{}, kTwoFour);
}

TEST_CASE("every kind of edit leaves a full section valid", "[section-edit]")
{
    const auto edits = oneOfEachEdit();
    std::set<std::size_t> testedKinds;
    for (const auto& edit : edits)
    {
        testedKinds.insert(edit.index());
    }
    REQUIRE(testedKinds.size() == std::variant_size_v<SectionEdit>);

    const Repeat repeat = GENERATE(Repeat{.startSlot = 1, .bodySlotCount = 2},
                                   Repeat{.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    const auto section = withRepeat(oneBarChords(kBarsInFullSection), repeat);
    for (const auto& edit : edits)
    {
        CAPTURE(edit.index());
        const auto result = applyEdit(section, edit, kCommonTime);

        CHECK_FALSE(isPastMaxLength(result.section, kCommonTime));
        CHECK((!result.section.repeat || isValidRepeat(*result.section.repeat, result.section.slots.size())));
        CHECK((result.outcome == EditOutcome::Changed || result.section == section));
    }
}
