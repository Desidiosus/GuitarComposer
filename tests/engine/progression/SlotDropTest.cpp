// SPDX-License-Identifier: GPL-3.0-or-later
#include "SectionEditHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;
constexpr double kHalfBar = 2.0;

Section fullWithChordInOnlyEndingSlot()
{
    Section section{.slots = std::vector(kBarsInFullSection, noChord(kCommonTimeBarBeats))};
    section.slots[1] = slot("Em", kCommonTimeBarBeats);
    return withRepeat(section, {.firstEndingSlotCount = 1});
}

SlotRange droppedSlots(const Section& section, const SectionEdit& edit)
{
    return applyEdit(section, edit, kCommonTime).changes.insertedSlots;
}

} // namespace

TEST_CASE("a copied chord keeps its length and leaves the original", "[slot-drop]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar)}};

    CHECK(editedSection(section, CopySlots{.indices = {1}}).slots ==
          std::vector{slot("C", kHalfBar), slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar), slot("G", kHalfBar)});
}

TEST_CASE("copied chords go in side by side", "[slot-drop]")
{
    const CopySlots edit{.indices = {0, 2}, .target = {.index = 4}};

    CHECK(editedSection(fourChords(), edit).slots == oneBarChords({"Em", "C", "G", "D", "Em", "G"}).slots);
    CHECK(droppedSlots(fourChords(), edit) == SlotRange{.first = 4, .count = 2});
}

TEST_CASE("copying more chords than fit is rejected", "[slot-drop]")
{
    const auto section = oneBarChords(kBarsInFullSection - 1);

    CHECK(isFull(editedSection(section, CopySlots{.indices = {0}, .target = {.index = 1}}), kCommonTime));
    checkRejected(section, CopySlots{.indices = {0, 1}, .target = {.index = 1}});
}

TEST_CASE("chords copied to a repeat's end sign join the segment they are given", "[slot-drop]")
{
    const Repeat repeat{.startSlot = 1, .bodySlotCount = 2};
    const auto section = withRepeat(fourChords(), repeat);
    CopySlots edit{.indices = {0, 3}, .target = {.index = 3, .segmentSource = SegmentSource::PreviousSlot}};

    CHECK(editedSection(section, edit).repeat == Repeat{.startSlot = 1, .bodySlotCount = 4});
    edit.target.segmentSource = SegmentSource::NextSlot;
    CHECK(editedSection(section, edit).repeat == repeat);
}

TEST_CASE("a chord moved onto a later one replaces it and closes its old slot", "[slot-drop]")
{
    const auto edited = editedSection(unevenChords(), MoveSlotOnto{.index = 0, .replacedIndex = 2});

    CHECK(edited.slots == std::vector{slot("C", kHalfBar), slot("Em", kHalfBar), slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a chord moved onto an earlier one replaces it and closes its old slot", "[slot-drop]")
{
    const auto edited = editedSection(unevenChords(), MoveSlotOnto{.index = 3, .replacedIndex = 1});

    CHECK(edited.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("D", kHalfBar), slot("G", kHalfBar)});
}

TEST_CASE("a chord moved onto another is reported where the replaced one ended up", "[slot-drop]")
{
    CHECK(droppedSlots(unevenChords(), MoveSlotOnto{.index = 0, .replacedIndex = 2}) ==
          SlotRange{.first = 1, .count = 1});
    CHECK(droppedSlots(unevenChords(), MoveSlotOnto{.index = 3, .replacedIndex = 1}) ==
          SlotRange{.first = 1, .count = 1});
    CHECK(droppedSlots(fullWithChordInOnlyEndingSlot(), MoveSlotOnto{.index = 1, .replacedIndex = 2}) ==
          SlotRange{.first = 2, .count = 1});
}

TEST_CASE("a chord moved onto a rest fills it", "[slot-drop]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(editedSection(section, MoveSlotOnto{.index = 0, .replacedIndex = 1}).slots ==
          std::vector{slot("Em", kHalfBar)});
}

TEST_CASE("a rest moved onto a chord replaces it with a rest", "[slot-drop]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(editedSection(section, MoveSlotOnto{.index = 1, .replacedIndex = 0}).slots ==
          std::vector{noChord(kCommonTimeBarBeats)});
}

TEST_CASE("a rest moved onto a rest leaves one rest", "[slot-drop]")
{
    const Section section{.slots = {noChord(kCommonTimeBarBeats), noChord(kHalfBar)}};

    CHECK(editedSection(section, MoveSlotOnto{.index = 0, .replacedIndex = 1}).slots == std::vector{noChord(kHalfBar)});
}

TEST_CASE("an ending's only chord moved onto another leaves a rest", "[slot-drop]")
{
    const auto section = fullWithChordInOnlyEndingSlot();

    const auto edited = editedSection(section, MoveSlotOnto{.index = 1, .replacedIndex = 2});

    CHECK(edited.slots.size() == section.slots.size());
    CHECK(edited.slots[1] == noChord(kCommonTimeBarBeats));
    CHECK(edited.slots[2] == slot("Em", kCommonTimeBarBeats));
    CHECK(edited.repeat == section.repeat);
}

TEST_CASE("moving the only chord of a repeat onto another removes the repeat", "[slot-drop]")
{
    const auto section = withRepeat(oneBarChords({"Em", "C"}), {.bodySlotCount = 1});

    const auto edited = editedSection(section, MoveSlotOnto{.index = 0, .replacedIndex = 1});

    CHECK(edited.slots == std::vector{slot("Em", kCommonTimeBarBeats)});
    CHECK_FALSE(edited.repeat.has_value());
}

TEST_CASE("a chord copied onto another keeps the slot's length", "[slot-drop]")
{
    const auto edited = editedSection(unevenChords(), CopySlotOnto{.index = 0, .replacedIndex = 1});

    CHECK(edited.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("Em", kHalfBar), slot("G", kHalfBar),
                                      slot("D", kCommonTimeBarBeats)});
}

TEST_CASE("a copy can replace a chord in a full section", "[slot-drop]")
{
    auto section = fullSection();
    section.slots[0] = slot("Em", kCommonTimeBarBeats);

    const auto edited = editedSection(section, CopySlotOnto{.index = 0, .replacedIndex = 1});

    CHECK(edited.slots.size() == kQuarterNotesInFullSection);
    CHECK(edited.slots[1] == slot("Em", kQuarterNote));
}

TEST_CASE("a chord dropped onto itself changes nothing", "[slot-drop]")
{
    checkUnchanged(unevenChords(), MoveSlotOnto{.index = 1, .replacedIndex = 1});
    checkUnchanged(unevenChords(), CopySlotOnto{.index = 1, .replacedIndex = 1});
}

TEST_CASE("a drop from or onto a missing slot is rejected", "[slot-drop]")
{
    const auto section = unevenChords();
    const auto pastEnd = section.slots.size();

    checkRejected(section, MoveSlotOnto{.index = pastEnd, .replacedIndex = 1});
    checkRejected(section, MoveSlotOnto{.index = 1, .replacedIndex = pastEnd});
    checkRejected(section, CopySlotOnto{.index = pastEnd, .replacedIndex = 1});
    checkRejected(section, CopySlotOnto{.index = 1, .replacedIndex = pastEnd});
}
