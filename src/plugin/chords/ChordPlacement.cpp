// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include "engine/progression/Repeat.h"
#include "engine/progression/Slots.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>
#include <utility>
#include <vector>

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

progression::SectionEdit slotDropEdit(const std::span<const std::size_t> dragged, const RowDrop drop,
                                      const bool copying)
{
    if (dragged.size() == 1 && drop.kind == DropKind::Replace)
    {
        const auto index = dragged.front();
        if (copying)
        {
            return progression::CopySlotOnto{.index = index, .replacedIndex = drop.index};
        }
        return progression::MoveSlotOnto{.index = index, .replacedIndex = drop.index};
    }
    const progression::InsertPoint target{.index = drop.index, .segmentSource = drop.segmentSource};
    std::vector indices(dragged.begin(), dragged.end());
    if (copying)
    {
        return progression::CopySlots{.indices = std::move(indices), .target = target};
    }
    return progression::MoveSlots{.indices = std::move(indices), .target = target};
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
