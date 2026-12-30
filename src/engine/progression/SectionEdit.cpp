// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/SectionEdit.h"

#include "engine/math/FloatCompare.h"
#include "engine/progression/Repeat.h"
#include "engine/progression/Slots.h"
#include "engine/progression/SlotsDetail.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace guitarcomposer::progression
{

namespace
{

bool isRestOrPlayable(const std::optional<Chord>& chord)
{
    return !chord || hasPlayableNotes(*chord);
}

std::optional<SlotChanges> tryEdit(session::Section& section, const InsertBar& edit, const theory::Meter& songMeter)
{
    const double lengthBeats = std::min(barLengthInBeatsAt(section, edit.index, songMeter), kMaxSlotBeats);
    if (!isRestOrPlayable(edit.chord) || !isValidSlotLength(lengthBeats))
    {
        return std::nullopt;
    }
    if (!detail::insertSlotUnchecked(section, edit.index, {.chord = edit.chord, .lengthBeats = lengthBeats},
                                     edit.segmentSource))
    {
        return std::nullopt;
    }
    return SlotChanges{.insertedSlots = {.first = edit.index, .count = 1}};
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
    return SlotChanges{.erasedSlots = detail::removeSlots(section, edit.indices)};
}

bool isLastSlotAfterRepeat(const session::Section& section, const std::size_t index)
{
    const bool last = index + 1 == section.slots.size();
    return last && (!section.repeat || index >= section.repeat->end());
}

std::optional<SlotChanges> tryEdit(session::Section& section, const CutSlots& edit, const theory::Meter&)
{
    SlotChanges changes;
    auto cut = detail::indicesInRange(section, edit.indices);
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
    for (const auto index : detail::indicesInRange(section, edit.indices))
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
    const std::size_t afterErasing = indexAfterErasing(slot, erasedSlots);
    return afterErasing >= insertedSlots.first ? afterErasing + insertedSlots.count : afterErasing;
}

EditResult applyEdit(const session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter)
{
    auto edited = section;
    auto changes = std::visit([&](const auto& sectionEdit) { return tryEdit(edited, sectionEdit, songMeter); }, edit);
    if (!changes || !detail::canLengthenBy(section, edited.lengthBeats() - section.lengthBeats(), songMeter))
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

bool canInsertBar(const session::Section& section, const std::size_t index, const theory::Meter& songMeter)
{
    return applyEdit(section, InsertBar{.index = index}, songMeter).outcome == EditOutcome::Changed;
}

} // namespace guitarcomposer::progression
