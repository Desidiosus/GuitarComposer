// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include "engine/progression/Repeat.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

bool dropChord(session::Section& section, const RowDrop drop, const progression::Chord& chord,
               const theory::Meter& songMeter)
{
    if (drop.kind == DropKind::Insert)
    {
        return progression::insertChord(section, drop.index, chord, songMeter, drop.segmentSource);
    }
    return progression::replaceChord(section, drop.index, chord);
}

std::optional<std::size_t> moveToDrop(session::Section& section, const std::size_t from, const RowDrop drop)
{
    if (drop.kind == DropKind::Replace)
    {
        return progression::moveSlotOnto(section, from, drop.index);
    }
    return progression::moveSlot(section, from, drop.index, drop.segmentSource) ? std::optional(drop.index)
                                                                                : std::nullopt;
}

std::optional<std::size_t> copyToDrop(session::Section& section, const std::size_t from, const RowDrop drop)
{
    const bool copied = drop.kind == DropKind::Replace
                            ? progression::copySlotOnto(section, from, drop.index)
                            : progression::copySlot(section, from, drop.index, drop.segmentSource);
    return copied ? std::optional(drop.index) : std::nullopt;
}

namespace
{

std::optional<std::size_t> dropWithoutAddingRests(session::Section& section, const std::span<const std::size_t> dragged,
                                                  const RowDrop drop, const bool copying)
{
    if (dragged.size() > 1)
    {
        const auto moveOrCopy = copying ? progression::copySlots : progression::moveSlots;
        return moveOrCopy(section, dragged, drop.index, drop.segmentSource);
    }
    const auto moveOrCopy = copying ? copyToDrop : moveToDrop;
    return moveOrCopy(section, dragged.front(), drop);
}

} // namespace

std::optional<DropResult> moveOrCopyDragged(session::Section& section, const std::span<const std::size_t> dragged,
                                            const RowDrop drop, const bool copying, const theory::Meter& songMeter)
{
    if (dragged.empty())
    {
        return std::nullopt;
    }
    const auto before = section;
    const auto first = dropWithoutAddingRests(section, dragged, drop, copying);
    if (!first)
    {
        return std::nullopt;
    }
    auto addedRests = progression::alignMovedSignsToBarLines(section, before, songMeter);
    return DropResult{.first = indexAfterAddedRests(*first, addedRests), .addedRests = std::move(addedRests)};
}

std::size_t indexAfterAddedRests(std::size_t index, const std::span<const std::size_t> addedRests)
{
    for (const auto rest : addedRests)
    {
        if (rest <= index)
        {
            ++index;
        }
    }
    return index;
}

bool isDropRejected(const session::Section& section, const std::span<const std::size_t> from, const RowDrop drop,
                    const bool copying)
{
    return drop.kind == DropKind::Insert && !progression::canInsertSlotsFrom(section, from, copying);
}

namespace
{

bool canMoveSign(const session::Section& section, const theory::Meter& songMeter, const SignPosition target)
{
    switch (target.kind)
    {
    case SignKind::RepeatStart:
        return progression::canMoveRepeatStart(section, songMeter, target.slotIndex);
    case SignKind::RepeatEnd:
        return progression::canMoveRepeatEnd(section, songMeter, target.slotIndex);
    }
    std::unreachable();
}

} // namespace

SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, const float x)
{
    const double beats = beatsAt(layout, x);
    const auto canMoveTo = [&](const std::size_t index)
    { return index == sign.slotIndex || canMoveSign(section, songMeter, {.kind = sign.kind, .slotIndex = index}); };
    const auto distance = [&](const std::size_t index) { return std::abs(section.startBeatsOf(index) - beats); };
    auto targets = std::views::iota(std::size_t{0}, section.slots.size() + 1) | std::views::filter(canMoveTo);
    return {.kind = sign.kind, .slotIndex = *std::ranges::min_element(targets, {}, distance)};
}

void moveSign(session::Section& section, const SignPosition target)
{
    switch (target.kind)
    {
    case SignKind::RepeatStart:
        progression::moveRepeatStart(section, target.slotIndex);
        return;
    case SignKind::RepeatEnd:
        progression::moveRepeatEnd(section, target.slotIndex);
        return;
    }
}

} // namespace guitarcomposer::plugin
