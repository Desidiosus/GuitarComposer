// SPDX-License-Identifier: GPL-3.0-or-later
#include "SectionEditHelpers.h"
#include "SessionTestData.h"
#include "engine/progression/Repeat.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kQuarterNote = 1.0;
constexpr double kHalfBar = 2.0;
constexpr std::size_t kMaxSmallSectionSlots = 4;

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

std::vector<std::optional<Repeat>> repeatsIn(const std::size_t slotCount)
{
    std::vector<std::optional<Repeat>> repeats{std::nullopt};
    for (std::size_t start = 0; start < slotCount; ++start)
    {
        for (std::size_t bodyCount = 1; start + bodyCount <= slotCount; ++bodyCount)
        {
            for (std::size_t endingCount = 0; start + bodyCount + endingCount <= slotCount; ++endingCount)
            {
                repeats.push_back(
                    Repeat{.startSlot = start, .bodySlotCount = bodyCount, .firstEndingSlotCount = endingCount});
            }
        }
    }
    return repeats;
}

Section filledToMaxLength(Section section)
{
    section.slots.front().lengthBeats += beatsLeft(section, kCommonTime);
    return section;
}

std::vector<Section> smallSections()
{
    std::vector<Section> sections;
    for (std::size_t slotCount = 1; slotCount <= kMaxSmallSectionSlots; ++slotCount)
    {
        const auto uneven = unevenChords();
        const Section withoutRest{
            .slots = {uneven.slots.begin(), uneven.slots.begin() + static_cast<std::ptrdiff_t>(slotCount)}};
        auto withRest = withoutRest;
        withRest.slots.back().chord.reset();
        for (const auto& repeat : repeatsIn(slotCount))
        {
            for (auto section : {withoutRest, withRest})
            {
                section.repeat = repeat;
                sections.push_back(section);
                sections.push_back(filledToMaxLength(section));
            }
        }
    }
    return sections;
}

std::vector<std::vector<std::size_t>> slotCombinations(const std::size_t slotCount)
{
    std::vector<std::vector<std::size_t>> combinations;
    for (std::size_t mask = 1; mask < std::size_t{1} << slotCount; ++mask)
    {
        auto& indices = combinations.emplace_back();
        for (std::size_t slot = 0; slot < slotCount; ++slot)
        {
            if ((mask >> slot & 1) != 0)
            {
                indices.push_back(slot);
            }
        }
    }
    return combinations;
}

std::vector<InsertPoint> insertPointsIn(const Section& section)
{
    std::vector<InsertPoint> points;
    for (std::size_t index = 0; index <= section.slots.size(); ++index)
    {
        points.push_back({.index = index, .segmentSource = SegmentSource::PreviousSlot});
        points.push_back({.index = index, .segmentSource = SegmentSource::NextSlot});
    }
    return points;
}

std::vector<ChordSlot> withChordsRemoved(std::vector<ChordSlot> slots, const std::vector<std::size_t>& indices)
{
    for (const auto index : indices)
    {
        slots[index].chord.reset();
    }
    return slots;
}

void checkEverySlotIsKeptOrDropped(const Section& section, const SectionEdit& edit,
                                   const std::vector<ChordSlot>& keptSlots, const std::vector<ChordSlot>& dropped)
{
    const auto [outcome, edited, changes] = applyEdit(section, edit, kCommonTime);
    const auto& [erased, inserted] = changes;
    if (inserted.count == 0)
    {
        CHECK(edited == section);
        CHECK((outcome != EditOutcome::Rejected || isFull(section, kCommonTime)));
        return;
    }
    std::vector<ChordSlot> expected(section.slots.size() - erased.size() + inserted.count);
    for (std::size_t slot = 0; slot < section.slots.size(); ++slot)
    {
        if (const auto index = changes.indexAfterEdit(slot))
        {
            expected.at(*index) = keptSlots[slot];
        }
    }
    for (std::size_t position = 0; position < inserted.count; ++position)
    {
        expected.at(inserted.first + position) = dropped.at(position);
    }
    CHECK(edited.slots == expected);
    CHECK((!edited.repeat || isValidRepeat(*edited.repeat, edited.slots.size())));
    CHECK_FALSE(isPastMaxLength(edited, kCommonTime));
}

void checkStaysInPlace(const Section& section, const MoveSlots& edit)
{
    checkUnchanged(section, edit);
    CHECK(droppedSlots(section, edit).count == 0);
}

} // namespace

TEST_CASE("moving a chord shifts the chords it passes", "[slot-drop]")
{
    CHECK(editedSection(unevenChords(), MoveSlots{.indices = {0}, .target = {.index = 3}}).slots ==
          std::vector{slot("C", kHalfBar), slot("G", kHalfBar), slot("Em", kCommonTimeBarBeats),
                      slot("D", kCommonTimeBarBeats)});
    CHECK(editedSection(unevenChords(), MoveSlots{.indices = {3}}).slots ==
          std::vector{slot("D", kCommonTimeBarBeats), slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar),
                      slot("G", kHalfBar)});
}

TEST_CASE("chords moved together go in side by side in their order", "[slot-drop]")
{
    const MoveSlots toEnd{.indices = {0, 2}, .target = {.index = 4}};
    const MoveSlots toStart{.indices = {1, 3}};

    CHECK(editedSection(fourChords(), toEnd).slots == oneBarChords({"C", "D", "Em", "G"}).slots);
    CHECK(droppedSlots(fourChords(), toEnd) == SlotRange{.first = 2, .count = 2});
    CHECK(editedSection(fourChords(), toStart).slots == oneBarChords({"C", "D", "Em", "G"}).slots);
    CHECK(droppedSlots(fourChords(), toStart) == SlotRange{.first = 0, .count = 2});
}

TEST_CASE("separated chords dropped between themselves end up side by side", "[slot-drop]")
{
    const MoveSlots edit{.indices = {0, 2}, .target = {.index = 1}};

    CHECK(editedSection(fourChords(), edit).slots == oneBarChords({"Em", "G", "C", "D"}).slots);
}

TEST_CASE("a move says where the slots it passes end up", "[slot-drop]")
{
    CHECK(indicesAfterEdit(fourChords(), MoveSlots{.indices = {0}, .target = {.index = 3}}) ==
          IndicesAfterEdit{std::nullopt, 0, 1, 3});
    CHECK(indicesAfterEdit(fourChords(), MoveSlots{.indices = {3}, .target = {.index = 1}}) ==
          IndicesAfterEdit{0, 2, 3, std::nullopt});
    CHECK(indicesAfterEdit(fourChords(), MoveSlots{.indices = {0, 2}, .target = {.index = 3}}) ==
          IndicesAfterEdit{std::nullopt, 0, std::nullopt, 3});
}

TEST_CASE("a moved chord that leaves a rest pushes back everything after its drop", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.firstEndingSlotCount = 1});

    CHECK(indicesAfterEdit(section, MoveSlots{.indices = {1}, .target = {.index = 3}}) == IndicesAfterEdit{0, 1, 2, 4});
}

TEST_CASE("a chord moved past an identical one is reported at its new index", "[slot-drop]")
{
    const auto section = oneBarChords({"Em", "Em", "C"});
    const MoveSlots edit{.indices = {0}, .target = {.index = 2}};

    checkUnchanged(section, edit);
    CHECK(droppedSlots(section, edit) == SlotRange{.first = 1, .count = 1});
    CHECK(indicesAfterEdit(section, edit) == IndicesAfterEdit{std::nullopt, 0, 2});
}

TEST_CASE("several chords moved past identical ones stay where they were", "[slot-drop]")
{
    checkStaysInPlace(oneBarChords({"Em", "Em", "Em", "C"}), MoveSlots{.indices = {0, 1}, .target = {.index = 3}});
}

TEST_CASE("chords dropped where they already are change nothing", "[slot-drop]")
{
    checkStaysInPlace(fourChords(), MoveSlots{.indices = {1}, .target = {.index = 1}});
    checkStaysInPlace(fourChords(), MoveSlots{.indices = {1}, .target = {.index = 2}});
    for (const std::size_t index : {1, 2, 3})
    {
        checkStaysInPlace(fourChords(), MoveSlots{.indices = {1, 2}, .target = {.index = index}});
    }
}

TEST_CASE("chords dropped in their own place in a full section are not rejected", "[slot-drop]")
{
    const auto section = withRepeat(oneBarChords(kBarsInFullSection), {.firstEndingSlotCount = 2});

    checkStaysInPlace(section, MoveSlots{.indices = {1, 2}, .target = {.index = 2}});
}

TEST_CASE("a drop past the end of the section is rejected", "[slot-drop]")
{
    checkRejected(fourChords(), MoveSlots{.indices = {0}, .target = {.index = 5}});
    checkRejected(fourChords(), CopySlots{.indices = {0}, .target = {.index = 5}});
}

TEST_CASE("moving a chord out of the repeat shortens it", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto edited = editedSection(section, MoveSlots{.indices = {1}, .target = {.index = 4}});

    CHECK(edited.slots == oneBarChords({"Em", "G", "D", "C"}).slots);
    CHECK(edited.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("moving a chord into the repeat grows it", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto edited = editedSection(section, MoveSlots{.indices = {0}, .target = {.index = 2}});

    CHECK(edited.slots == oneBarChords({"C", "Em", "G", "D"}).slots);
    CHECK(edited.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
}

TEST_CASE("the first or last chord of a repeat moves out across its sign", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto movedBeforeSign = editedSection(
        section, MoveSlots{.indices = {1}, .target = {.index = 1, .segmentSource = SegmentSource::PreviousSlot}});
    const auto movedAfterSign = editedSection(section, MoveSlots{.indices = {2}, .target = {.index = 3}});

    CHECK(movedBeforeSign.slots == section.slots);
    CHECK(movedBeforeSign.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
    CHECK(movedAfterSign.slots == section.slots);
    CHECK(movedAfterSign.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
}

TEST_CASE("a chord moves before a repeat that starts the section", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 2});

    const auto edited =
        editedSection(section, MoveSlots{.indices = {3}, .target = {.segmentSource = SegmentSource::PreviousSlot}});

    CHECK(edited.slots == oneBarChords({"D", "Em", "C", "G"}).slots);
    CHECK(edited.repeat == Repeat{.startSlot = 1, .bodySlotCount = 2});
}

TEST_CASE("a repeat's only slot dropped beside itself changes nothing", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1});

    for (const auto segmentSource : {SegmentSource::PreviousSlot, SegmentSource::NextSlot})
    {
        checkStaysInPlace(section, MoveSlots{.indices = {1}, .target = {.index = 1, .segmentSource = segmentSource}});
        checkStaysInPlace(section, MoveSlots{.indices = {1}, .target = {.index = 2, .segmentSource = segmentSource}});
    }
}

TEST_CASE("a rest alone in an ending stays put when dropped beside itself", "[slot-drop]")
{
    const auto section = withRepeat(
        {.slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)}},
        {.firstEndingSlotCount = 1});

    checkStaysInPlace(section,
                      MoveSlots{.indices = {1}, .target = {.index = 1, .segmentSource = SegmentSource::PreviousSlot}});
}

TEST_CASE("moving the only chord of an ending leaves a rest", "[slot-drop]")
{
    const Repeat repeat{.firstEndingSlotCount = 1};
    const auto section = withRepeat(unevenChords(), repeat);

    const auto edited = editedSection(section, MoveSlots{.indices = {1}, .target = {.index = 4}});

    CHECK(edited.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kHalfBar), slot("G", kHalfBar),
                                      slot("D", kCommonTimeBarBeats), slot("C", kHalfBar)});
    CHECK(edited.repeat == repeat);
}

TEST_CASE("the only chord of a body or ending dropped just before it leaves a rest", "[slot-drop]")
{
    const auto withOneSlotBody =
        withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    const auto withOneSlotEnding = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});

    const auto droppedBeforeBody =
        editedSection(withOneSlotBody,
                      MoveSlots{.indices = {1}, .target = {.index = 1, .segmentSource = SegmentSource::PreviousSlot}});
    const auto droppedBeforeEnding =
        editedSection(withOneSlotEnding,
                      MoveSlots{.indices = {2}, .target = {.index = 2, .segmentSource = SegmentSource::PreviousSlot}});

    CHECK(droppedBeforeBody.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                                 noChord(kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                                 slot("D", kCommonTimeBarBeats)});
    CHECK(droppedBeforeBody.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    CHECK(droppedBeforeEnding.slots == std::vector{slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats),
                                                   slot("G", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats),
                                                   slot("D", kCommonTimeBarBeats)});
    CHECK(droppedBeforeEnding.repeat == Repeat{.bodySlotCount = 3, .firstEndingSlotCount = 1});
}

TEST_CASE("the only chord of a body or ending dropped after itself stays put", "[slot-drop]")
{
    const auto withOneSlotBody =
        withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    const auto withOneSlotEnding = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});

    checkStaysInPlace(withOneSlotBody,
                      MoveSlots{.indices = {1}, .target = {.index = 2, .segmentSource = SegmentSource::PreviousSlot}});
    checkStaysInPlace(withOneSlotEnding,
                      MoveSlots{.indices = {2}, .target = {.index = 3, .segmentSource = SegmentSource::PreviousSlot}});
}

TEST_CASE("all chords of an ending dropped right after the end sign leave a rest", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.firstEndingSlotCount = 2});
    const MoveSlots edit{.indices = {1, 2}, .target = {.index = 3}};

    const auto edited = editedSection(section, edit);

    CHECK(edited.slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats),
                                      slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                                      slot("D", kCommonTimeBarBeats)});
    CHECK(edited.repeat == Repeat{.firstEndingSlotCount = 1});
    CHECK(droppedSlots(section, edit) == SlotRange{.first = 2, .count = 2});
}

TEST_CASE("a chord right after the end sign dropped before it joins the first ending", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.firstEndingSlotCount = 1});

    const auto edited = editedSection(
        section, MoveSlots{.indices = {2}, .target = {.index = 2, .segmentSource = SegmentSource::PreviousSlot}});

    CHECK(edited.slots == section.slots);
    CHECK(edited.repeat == Repeat{.firstEndingSlotCount = 2});
}

TEST_CASE("a move that leaves a rest is rejected in a full section", "[slot-drop]")
{
    checkRejected(fullWithChordInOnlyEndingSlot(), MoveSlots{.indices = {1}, .target = {.index = 4}});
}

TEST_CASE("a chord moves across a sign in a full section", "[slot-drop]")
{
    const auto section = withRepeat(fullSection(), {.startSlot = 4, .bodySlotCount = 4});

    const auto edited = editedSection(section, MoveSlots{.indices = {0}, .target = {.index = 11}});

    CHECK(edited.slots.size() == section.slots.size());
    CHECK(edited.repeat == Repeat{.startSlot = 3, .bodySlotCount = 4});
}

TEST_CASE("chords across a repeat's start move to either side of its sign", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    MoveSlots edit{.indices = {0, 1}, .target = {.index = 1}};

    const auto movedInsideRepeat = editedSection(section, edit);
    edit.target.segmentSource = SegmentSource::PreviousSlot;
    const auto movedBeforeSign = editedSection(section, edit);

    CHECK(movedInsideRepeat.slots == section.slots);
    CHECK(movedInsideRepeat.repeat == Repeat{.startSlot = 0, .bodySlotCount = 3});
    CHECK(movedBeforeSign.slots == section.slots);
    CHECK(movedBeforeSign.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
}

TEST_CASE("chords across a repeat's start dropped at bar 1 stay before it", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});

    const auto edited = editedSection(section, MoveSlots{.indices = {0, 1}});

    CHECK(edited.slots == section.slots);
    CHECK(edited.repeat == Repeat{.startSlot = 2, .bodySlotCount = 1});
}

TEST_CASE("chords across a repeat's end move to either side of its sign", "[slot-drop]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    MoveSlots edit{.indices = {2, 3}, .target = {.index = 3}};

    const auto movedAfterSign = editedSection(section, edit);
    edit.target.segmentSource = SegmentSource::PreviousSlot;
    const auto movedInsideRepeat = editedSection(section, edit);

    CHECK(movedAfterSign.slots == section.slots);
    CHECK(movedAfterSign.repeat == Repeat{.startSlot = 1, .bodySlotCount = 1});
    CHECK(movedInsideRepeat.slots == section.slots);
    CHECK(movedInsideRepeat.repeat == Repeat{.startSlot = 1, .bodySlotCount = 3});
}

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

TEST_CASE("after a drop every slot is a kept one or a dropped one or a rest", "[slot-drop]")
{
    for (const auto& section : smallSections())
    {
        for (const auto& dragged : slotCombinations(section.slots.size()))
        {
            const auto dropped = slotsAt(section, dragged);
            const auto withRestsLeftBehind = withChordsRemoved(section.slots, dragged);
            for (const auto& target : insertPointsIn(section))
            {
                checkEverySlotIsKeptOrDropped(section, MoveSlots{.indices = dragged, .target = target},
                                              withRestsLeftBehind, dropped);
                checkEverySlotIsKeptOrDropped(section, CopySlots{.indices = dragged, .target = target}, section.slots,
                                              dropped);
            }
        }
    }
}

TEST_CASE("after a drop on a chord every slot is kept or dropped or a rest", "[slot-drop]")
{
    for (const auto& section : smallSections())
    {
        const auto slotCount = section.slots.size();
        for (std::size_t dragged = 0; dragged < slotCount; ++dragged)
        {
            for (std::size_t replaced = 0; replaced < slotCount; ++replaced)
            {
                const std::vector dropped{ChordSlot{.chord = section.slots[dragged].chord,
                                                    .lengthBeats = section.slots[replaced].lengthBeats}};
                const MoveSlotOnto move{.index = dragged, .replacedIndex = replaced};
                const CopySlotOnto copy{.index = dragged, .replacedIndex = replaced};
                CHECK(applyEdit(section, move, kCommonTime).outcome != EditOutcome::Rejected);
                CHECK(applyEdit(section, copy, kCommonTime).outcome != EditOutcome::Rejected);
                checkEverySlotIsKeptOrDropped(section, move, withChordsRemoved(section.slots, {dragged}), dropped);
                checkEverySlotIsKeptOrDropped(section, copy, section.slots, dropped);
            }
        }
    }
}
