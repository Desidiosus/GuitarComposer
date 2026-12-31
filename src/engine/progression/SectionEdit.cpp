// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/SectionEdit.h"

#include "engine/math/FloatCompare.h"
#include "engine/progression/Repeat.h"
#include "engine/progression/SlotChangeHelpers.h"
#include "engine/progression/Slots.h"
#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

namespace guitarcomposer::progression
{

namespace
{

bool isRestOrPlayable(const std::optional<Chord>& chord)
{
    return !chord || hasPlayableNotes(*chord);
}

double newBarLength(const theory::Meter& meter, const double startBeats)
{
    return std::min(theory::barLengthInBeatsAt(meter, startBeats), kMaxSlotBeats);
}

std::optional<SlotChanges> tryInsertSlots(session::Section& section, const InsertPoint target,
                                          const std::span<const ChordSlot> slots)
{
    if (!helpers::insertSlotsWithoutLengthCheck(section, target, slots))
    {
        return std::nullopt;
    }
    return SlotChanges{.insertedSlots = {.first = target.index, .count = slots.size()}};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const InsertBar& edit, const theory::Meter& songMeter)
{
    const double lengthBeats =
        newBarLength(session::sectionMeter(section, songMeter), section.startBeatsOf(edit.index));
    if (!isRestOrPlayable(edit.chord) || !isValidSlotLength(lengthBeats))
    {
        return std::nullopt;
    }
    const std::array bar{ChordSlot{.chord = edit.chord, .lengthBeats = lengthBeats}};
    return tryInsertSlots(section, {.index = edit.index, .segmentSource = edit.segmentSource}, bar);
}

std::size_t slotCountWithin(const std::span<const ChordSlot> slots, const double maxBeats)
{
    std::size_t count = 0;
    double totalBeats = 0.0;
    for (const auto& slot : slots)
    {
        totalBeats += slot.lengthBeats;
        if (totalBeats > maxBeats + theory::kBeatTolerance)
        {
            break;
        }
        ++count;
    }
    return count;
}

std::optional<SlotChanges> tryEdit(session::Section& section, const InsertSlots& edit, const theory::Meter& songMeter)
{
    const std::size_t count = slotCountWithin(edit.slots, beatsLeft(section, songMeter));
    if (count == 0 || !helpers::insertSlotsWithoutLengthCheck(section, edit.target, std::span(edit.slots).first(count)))
    {
        return std::nullopt;
    }
    return SlotChanges{.insertedSlots = {.first = edit.target.index, .count = count},
                       .leftOutCount = edit.slots.size() - count};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const InsertChords& edit, const theory::Meter& songMeter)
{
    if (!std::ranges::all_of(edit.chords, hasPlayableNotes))
    {
        return std::nullopt;
    }
    const auto meter = session::sectionMeter(section, songMeter);
    double startBeats = section.startBeatsOf(edit.target.index);
    std::vector<ChordSlot> bars;
    for (const auto& chord : edit.chords)
    {
        const double lengthBeats = newBarLength(meter, startBeats);
        if (!isValidSlotLength(lengthBeats))
        {
            return std::nullopt;
        }
        bars.push_back({.chord = chord, .lengthBeats = lengthBeats});
        startBeats += lengthBeats;
    }
    return tryEdit(section, InsertSlots{.slots = std::move(bars), .target = edit.target}, songMeter);
}

std::optional<SlotChanges> tryEdit(session::Section& section, const ReplaceChord& edit, const theory::Meter&)
{
    if (edit.index >= section.slots.size() || !isRestOrPlayable(edit.chord))
    {
        return std::nullopt;
    }
    section.slots[edit.index].chord = edit.chord;
    return SlotChanges{.erasedSlots = {edit.index}, .insertedSlots = {.first = edit.index, .count = 1}};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const DeleteSlots& edit, const theory::Meter&)
{
    return SlotChanges{.erasedSlots = helpers::removeSlots(section, edit.indices)};
}

bool isLastSlotAfterRepeat(const session::Section& section, const std::size_t index)
{
    const bool last = index + 1 == section.slots.size();
    return last && (!section.repeat || index >= section.repeat->end());
}

std::optional<SlotChanges> tryEdit(session::Section& section, const CutSlots& edit, const theory::Meter&)
{
    SlotChanges changes;
    auto cut = helpers::indicesInRange(section, edit.indices);
    while (!cut.empty() && isLastSlotAfterRepeat(section, cut.back()))
    {
        section.slots.pop_back();
        changes.erasedSlots.insert(changes.erasedSlots.begin(), cut.back());
        cut.pop_back();
    }
    for (const auto index : cut)
    {
        section.slots[index].chord.reset();
    }
    return changes;
}

std::optional<SlotChanges> tryEdit(session::Section& section, const MultiplySlotLengths& edit, const theory::Meter&)
{
    for (const auto index : helpers::indicesInRange(section, edit.indices))
    {
        double& lengthBeats = section.slots[index].lengthBeats;
        lengthBeats *= edit.factor;
        if (!isValidSlotLength(lengthBeats) ||
            (lengthBeats < edit.minSlotBeats && !math::almostEqual(lengthBeats, edit.minSlotBeats)))
        {
            return std::nullopt;
        }
    }
    return SlotChanges{};
}

bool canSnapToGrid(const double beats, const double gridStepBeats)
{
    return std::isfinite(beats) && std::isfinite(gridStepBeats) && gridStepBeats > 0.0;
}

std::optional<SlotChanges> tryEdit(session::Section& section, const ResizeSlots& edit, const theory::Meter& songMeter)
{
    const double gridStepBeats = edit.gridStepBeats;
    const auto resized = helpers::indicesInRange(section, edit.indices);
    if (!std::ranges::binary_search(resized, edit.draggedIndex) || !canSnapToGrid(edit.endBeats, gridStepBeats))
    {
        return std::nullopt;
    }
    const auto [shortestSlotBeats, longestSlotBeats] = std::ranges::minmax(
        resized | std::views::transform([&](const std::size_t index) { return section.slots[index].lengthBeats; }));
    const double currentEnd = section.startBeatsOf(edit.draggedIndex + 1);
    const double maxAddedBeatsPerSlot =
        std::min(kMaxSlotBeats - longestSlotBeats, beatsLeft(section, songMeter) / static_cast<double>(resized.size()));
    const double earliestEnd =
        std::min(theory::firstGridLineFrom(currentEnd + gridStepBeats - shortestSlotBeats, gridStepBeats), currentEnd);
    const double latestEnd =
        std::max(theory::lastGridLineUpTo(currentEnd + maxAddedBeatsPerSlot, gridStepBeats), currentEnd);
    const double newEnd = std::clamp(theory::nearestGridLine(edit.endBeats, gridStepBeats), earliestEnd, latestEnd);
    for (const auto index : resized)
    {
        section.slots[index].lengthBeats += newEnd - currentEnd;
    }
    return SlotChanges{};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const MoveSlotStart& edit, const theory::Meter&)
{
    const auto [index, startBeats, gridStepBeats] = edit;
    if (index == 0 || index >= section.slots.size() || !canSnapToGrid(startBeats, gridStepBeats))
    {
        return std::nullopt;
    }
    const double previousStart = section.startBeatsOf(index - 1);
    const double currentStart = section.startBeatsOf(index);
    const double endBeats = section.startBeatsOf(index + 1);
    const double earliestStart = std::max(theory::firstGridLineFrom(previousStart + gridStepBeats, gridStepBeats),
                                          theory::firstGridLineFrom(endBeats - kMaxSlotBeats, gridStepBeats));
    const double latestStart = std::min(theory::lastGridLineUpTo(endBeats - gridStepBeats, gridStepBeats),
                                        theory::lastGridLineUpTo(previousStart + kMaxSlotBeats, gridStepBeats));
    const double newStart = std::clamp(theory::nearestGridLine(startBeats, gridStepBeats),
                                       std::min(earliestStart, currentStart), std::max(latestStart, currentStart));
    section.slots[index - 1].lengthBeats += newStart - currentStart;
    section.slots[index].lengthBeats -= newStart - currentStart;
    return SlotChanges{};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const MoveSlots& edit, const theory::Meter&)
{
    const auto moved = helpers::indicesInRange(section, edit.indices);
    if (edit.target.index > section.slots.size())
    {
        return std::nullopt;
    }
    if (moved.empty() || moveLeavesSlotsInPlace(section, moved, edit.target))
    {
        return SlotChanges{};
    }
    const auto original = section;
    auto erased = helpers::removeSlots(section, moved);
    const auto point = helpers::insertPointAfterRemoving(original, section, erased, edit.target);
    helpers::insertSlotsWithoutLengthCheck(section, point, slotsAt(original, moved));
    return SlotChanges{.erasedSlots = std::move(erased),
                       .insertedSlots = {.first = point.index, .count = moved.size()}};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const CopySlots& edit, const theory::Meter&)
{
    return tryInsertSlots(section, edit.target, slotsAt(section, edit.indices));
}

std::optional<SlotChanges> tryEdit(session::Section& section, const CopySlotOnto& edit, const theory::Meter&)
{
    const auto [index, replacedIndex] = edit;
    if (std::max(index, replacedIndex) >= section.slots.size())
    {
        return std::nullopt;
    }
    if (index == replacedIndex)
    {
        return SlotChanges{};
    }
    section.slots[replacedIndex].chord = section.slots[index].chord;
    return SlotChanges{.erasedSlots = {replacedIndex}, .insertedSlots = {.first = replacedIndex, .count = 1}};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const MoveSlotOnto& edit, const theory::Meter& songMeter)
{
    const auto [index, replacedIndex] = edit;
    auto changes = tryEdit(section, CopySlotOnto{.index = index, .replacedIndex = replacedIndex}, songMeter);
    if (!changes || index == replacedIndex)
    {
        return changes;
    }
    const auto erased = helpers::removeSlots(section, std::array{index});
    changes->insertedSlots.first = helpers::indexAfterErasing(replacedIndex, erased);
    changes->erasedSlots.insert(changes->erasedSlots.end(), erased.begin(), erased.end());
    std::ranges::sort(changes->erasedSlots);
    return changes;
}

std::optional<SlotChanges> tryEdit(session::Section& section, const AddRepeat& edit, const theory::Meter& songMeter)
{
    if (section.repeat || !hasChords(section))
    {
        return std::nullopt;
    }
    const auto bars = wholeBarsAround(section, songMeter, selectionRange(section, edit.indices));
    section.repeat = Repeat{.startSlot = bars.first, .bodySlotCount = bars.count};
    return isValidRepeat(*section.repeat, section.slots.size()) ? std::optional(SlotChanges{}) : std::nullopt;
}

std::optional<SlotChanges> tryEdit(session::Section& section, const RemoveRepeat&, const theory::Meter&)
{
    section.repeat.reset();
    return SlotChanges{};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const AddEndings& edit, const theory::Meter& songMeter)
{
    if (!section.repeat || section.repeat->hasEndings() || edit.firstSelected >= section.repeat->end())
    {
        return std::nullopt;
    }
    auto& repeat = *section.repeat;
    const auto start = wholeBarsAround(section, songMeter, {.first = edit.firstSelected, .count = 1}).first;
    if (start <= repeat.startSlot)
    {
        return std::nullopt;
    }
    repeat.firstEndingSlotCount = repeat.end() - start;
    repeat.bodySlotCount = start - repeat.startSlot;
    return SlotChanges{};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const RemoveEndings&, const theory::Meter&)
{
    if (section.repeat)
    {
        auto& repeat = *section.repeat;
        repeat.bodySlotCount += std::exchange(repeat.firstEndingSlotCount, 0);
    }
    return SlotChanges{};
}

bool canMoveSign(const session::Section& section, const theory::Meter& songMeter, const std::size_t startIndex,
                 const std::size_t endIndex, const std::size_t movedSignIndex)
{
    const auto meter = session::sectionMeter(section, songMeter);
    return endIndex <= section.slots.size() && isBarLineAt(section, meter, movedSignIndex) &&
           theory::spansWholeBar(meter, theory::nextBarLine(meter, section.startBeatsOf(startIndex)),
                                 section.startBeatsOf(endIndex));
}

std::optional<SlotChanges> tryEdit(session::Section& section, const MoveRepeatStart& edit,
                                   const theory::Meter& songMeter)
{
    if (!section.repeat)
    {
        return std::nullopt;
    }
    auto& repeat = *section.repeat;
    if (edit.index == repeat.startSlot)
    {
        return SlotChanges{};
    }
    const auto bodyEnd = repeat.bodyEnd();
    if (!canMoveSign(section, songMeter, edit.index, bodyEnd, edit.index))
    {
        return std::nullopt;
    }
    repeat.startSlot = edit.index;
    repeat.bodySlotCount = bodyEnd - edit.index;
    return SlotChanges{};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const MoveRepeatEnd& edit, const theory::Meter& songMeter)
{
    if (!section.repeat)
    {
        return std::nullopt;
    }
    auto& repeat = *section.repeat;
    if (edit.index == repeat.end())
    {
        return SlotChanges{};
    }
    if (!canMoveSign(section, songMeter, repeat.startSlot, edit.index, edit.index))
    {
        return std::nullopt;
    }
    if (repeat.hasEndings() && edit.index > repeat.bodyEnd())
    {
        repeat.firstEndingSlotCount = edit.index - repeat.bodyEnd();
        return SlotChanges{};
    }
    repeat.bodySlotCount = edit.index - repeat.startSlot;
    repeat.firstEndingSlotCount = 0;
    return SlotChanges{};
}

std::optional<SlotChanges> tryEdit(session::Section& section, const SetPassCount& edit, const theory::Meter&)
{
    if (!section.repeat)
    {
        return std::nullopt;
    }
    section.repeat->passCount = edit.passCount;
    if (!isValidRepeat(*section.repeat, section.slots.size()))
    {
        return std::nullopt;
    }
    return SlotChanges{};
}

} // namespace

std::optional<std::size_t> SlotChanges::indexAfterEdit(const std::size_t slot) const
{
    if (std::ranges::binary_search(erasedSlots, slot))
    {
        return std::nullopt;
    }
    const std::size_t afterErasing = helpers::indexAfterErasing(slot, erasedSlots);
    return afterErasing >= insertedSlots.first ? afterErasing + insertedSlots.count : afterErasing;
}

EditResult applyEdit(const session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter)
{
    auto edited = section;
    auto changes = std::visit([&](const auto& sectionEdit) { return tryEdit(edited, sectionEdit, songMeter); }, edit);
    if (!changes || !helpers::canLengthenBy(section, edited.lengthBeats() - section.lengthBeats(), songMeter))
    {
        return {.outcome = EditOutcome::Rejected, .section = section};
    }
    if (edited == section)
    {
        return {.outcome = EditOutcome::Unchanged, .section = section, .changes = std::move(*changes)};
    }
    return {.outcome = EditOutcome::Changed, .section = std::move(edited), .changes = std::move(*changes)};
}

EditOutcome applyEditInPlace(session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter)
{
    auto result = applyEdit(section, edit, songMeter);
    section = std::move(result.section);
    return result.outcome;
}

void copySlotLengths(const session::Section& source, session::Section& target)
{
    for (auto&& [sourceSlot, targetSlot] : std::views::zip(source.slots, target.slots))
    {
        targetSlot.lengthBeats = sourceSlot.lengthBeats;
    }
}

void applyResize(session::Section& section, const session::Section& sectionBeforeResize, const SectionEdit& edit,
                 const theory::Meter& songMeter)
{
    // Starting from the lengths before the drag lets a chord get its length back in a section past the max length.
    copySlotLengths(applyEdit(sectionBeforeResize, edit, songMeter).section, section);
}

bool canAddEndings(const session::Section& section, const std::size_t firstSelected, const theory::Meter& songMeter)
{
    return applyEdit(section, AddEndings{firstSelected}, songMeter).outcome == EditOutcome::Changed;
}

bool canInsertBar(const session::Section& section, const std::size_t index, const theory::Meter& songMeter)
{
    return applyEdit(section, InsertBar{.index = index}, songMeter).outcome == EditOutcome::Changed;
}

} // namespace guitarcomposer::progression
