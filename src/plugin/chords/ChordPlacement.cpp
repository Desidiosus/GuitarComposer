// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

progression::SectionEdit chordDropEdit(std::vector<progression::Chord> chords, const RowDrop drop)
{
    if (chords.size() == 1 && drop.kind == DropKind::Replace)
    {
        return progression::ReplaceChord{.index = drop.index, .chord = std::move(chords.front())};
    }
    return progression::InsertChords{.chords = std::move(chords), .target = insertPointOf(drop)};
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
    const auto target = insertPointOf(drop);
    std::vector indices(dragged.begin(), dragged.end());
    if (copying)
    {
        return progression::CopySlots{.indices = std::move(indices), .target = target};
    }
    return progression::MoveSlots{.indices = std::move(indices), .target = target};
}

void copySlotLengths(const session::Section& source, session::Section& target)
{
    for (auto&& [sourceSlot, targetSlot] : std::views::zip(source.slots, target.slots))
    {
        targetSlot.lengthBeats = sourceSlot.lengthBeats;
    }
}

void applyResize(session::Section& section, const session::Section& sectionBeforeResize,
                 const progression::SectionEdit& edit, const theory::Meter& songMeter)
{
    // Starting from the lengths before the drag lets a chord get its length back in a section past the max length.
    copySlotLengths(progression::applyEdit(sectionBeforeResize, edit, songMeter).section, section);
}

progression::SectionEdit signMoveEdit(const SignPosition target)
{
    switch (target.kind)
    {
    case SignKind::RepeatStart:
        return progression::MoveRepeatStart{target.index};
    case SignKind::RepeatEnd:
        return progression::MoveRepeatEnd{target.index};
    }
    std::unreachable();
}

SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, const float x)
{
    const double beats = beatsAt(layout, x);
    const auto distance = [&](const std::size_t index) { return std::abs(section.startBeatsOf(index) - beats); };
    const auto canMoveTo = [&](const std::size_t index)
    {
        const auto edit = signMoveEdit({.kind = sign.kind, .index = index});
        return progression::applyEdit(section, edit, songMeter).outcome != progression::EditOutcome::Rejected;
    };
    auto indices = std::views::iota(std::size_t{0}, section.slots.size() + 1) | std::ranges::to<std::vector>();
    std::ranges::stable_sort(indices, {}, distance);
    return {.kind = sign.kind, .index = *std::ranges::find_if(indices, canMoveTo)};
}

} // namespace guitarcomposer::plugin
