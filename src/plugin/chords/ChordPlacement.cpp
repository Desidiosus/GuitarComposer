// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include "engine/progression/Repeat.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

std::optional<progression::SlotRange> dropChords(session::Section& section, const RowDrop drop,
                                                 const std::span<const progression::Chord> chords,
                                                 const theory::Meter& songMeter)
{
    if (!std::ranges::all_of(chords, progression::hasPlayableNotes))
    {
        return std::nullopt;
    }
    if (chords.size() == 1 && drop.kind == DropKind::Replace)
    {
        const progression::ReplaceChord edit{.index = drop.index, .chord = chords.front()};
        if (progression::applyEditInPlace(section, edit, songMeter) == progression::EditOutcome::Rejected)
        {
            return std::nullopt;
        }
        return progression::SlotRange{.first = drop.index, .count = 1};
    }
    progression::SlotRange dropped{.first = drop.index, .count = 0};
    for (const auto& chord : chords)
    {
        const progression::InsertBar edit{.index = dropped.end(), .chord = chord, .segmentSource = drop.segmentSource};
        if (progression::applyEditInPlace(section, edit, songMeter) == progression::EditOutcome::Rejected)
        {
            break;
        }
        ++dropped.count;
    }
    return dropped.count > 0 ? std::optional(dropped) : std::nullopt;
}

namespace
{

std::optional<std::size_t> insertedSlotAfter(session::Section& section, const progression::SectionEdit& edit,
                                             const theory::Meter& songMeter)
{
    auto result = progression::applyEdit(section, edit, songMeter);
    section = std::move(result.section);
    const auto [first, count] = result.changes.insertedSlots;
    return count > 0 ? std::optional(first) : std::nullopt;
}

} // namespace

std::optional<std::size_t> moveToDrop(session::Section& section, const std::size_t from, const RowDrop drop,
                                      const theory::Meter& songMeter)
{
    if (drop.kind == DropKind::Replace)
    {
        return insertedSlotAfter(section, progression::MoveSlotOnto{.index = from, .replacedIndex = drop.index},
                                 songMeter);
    }
    return progression::moveSlot(section, from, drop.index, songMeter, drop.segmentSource) ? std::optional(drop.index)
                                                                                           : std::nullopt;
}

std::optional<std::size_t> copyToDrop(session::Section& section, const std::size_t from, const RowDrop drop,
                                      const theory::Meter& songMeter)
{
    if (drop.kind == DropKind::Replace)
    {
        return insertedSlotAfter(section, progression::CopySlotOnto{.index = from, .replacedIndex = drop.index},
                                 songMeter);
    }
    return progression::copySlot(section, from, drop.index, songMeter, drop.segmentSource) ? std::optional(drop.index)
                                                                                           : std::nullopt;
}

std::optional<std::size_t> moveOrCopyDragged(session::Section& section, const std::span<const std::size_t> dragged,
                                             const RowDrop drop, const bool copying, const theory::Meter& songMeter)
{
    if (dragged.empty())
    {
        return std::nullopt;
    }
    if (dragged.size() > 1)
    {
        const auto moveOrCopy = copying ? progression::copySlots : progression::moveSlots;
        return moveOrCopy(section, dragged, drop.index, songMeter, drop.segmentSource);
    }
    const auto moveOrCopy = copying ? copyToDrop : moveToDrop;
    return moveOrCopy(section, dragged.front(), drop, songMeter);
}

void resizeFromDragStart(session::Section& section, const session::Section& dragStart,
                         const std::function<void(session::Section&)>& resize)
{
    // Each step starts from the lengths the slots had when the drag began. In a section past the max length,
    // a chord made shorter in an earlier step couldn't be made longer again.
    for (auto&& [slot, slotAtDragStart] : std::views::zip(section.slots, dragStart.slots))
    {
        slot.lengthBeats = slotAtDragStart.lengthBeats;
    }
    resize(section);
}

bool isDropRejected(const session::Section& section, const std::span<const std::size_t> dragged, const RowDrop drop,
                    const bool copying, const theory::Meter& songMeter)
{
    if (!copying && dragged.size() > 1 &&
        progression::dropLeavesSlotsInPlace(section, dragged, drop.index, drop.segmentSource))
    {
        return false;
    }
    return drop.kind == DropKind::Insert && !progression::canInsertSlotsFrom(section, dragged, copying, songMeter);
}

namespace
{

bool canMoveSign(const session::Section& section, const theory::Meter& songMeter, const SignPosition target)
{
    switch (target.kind)
    {
    case SignKind::RepeatStart:
        return progression::canMoveRepeatStart(section, songMeter, target.index);
    case SignKind::RepeatEnd:
        return progression::canMoveRepeatEnd(section, songMeter, target.index);
    }
    std::unreachable();
}

} // namespace

SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, const float x)
{
    const double beats = beatsAt(layout, x);
    const auto canMoveTo = [&](const std::size_t index)
    { return index == sign.index || canMoveSign(section, songMeter, {.kind = sign.kind, .index = index}); };
    const auto distance = [&](const std::size_t index) { return std::abs(section.startBeatsOf(index) - beats); };
    auto targets = std::views::iota(std::size_t{0}, section.slots.size() + 1) | std::views::filter(canMoveTo);
    return {.kind = sign.kind, .index = *std::ranges::min_element(targets, {}, distance)};
}

void moveSign(session::Section& section, const SignPosition target)
{
    switch (target.kind)
    {
    case SignKind::RepeatStart:
        progression::moveRepeatStart(section, target.index);
        return;
    case SignKind::RepeatEnd:
        progression::moveRepeatEnd(section, target.index);
        return;
    }
}

} // namespace guitarcomposer::plugin
