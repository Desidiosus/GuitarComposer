// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"

#include "engine/progression/Repeat.h"
#include "engine/progression/Slots.h"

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

std::optional<std::size_t> moveToDrop(session::Section& section, const std::size_t from, const RowDrop drop,
                                      const theory::Meter& songMeter)
{
    if (drop.kind == DropKind::Replace)
    {
        return progression::moveSlotOnto(section, from, drop.index);
    }
    return progression::moveSlot(section, from, drop.index, songMeter, drop.segmentSource) ? std::optional(drop.index)
                                                                                           : std::nullopt;
}

std::optional<std::size_t> copyToDrop(session::Section& section, const std::size_t from, const RowDrop drop,
                                      const theory::Meter& songMeter)
{
    const bool copied = drop.kind == DropKind::Replace
                            ? progression::copySlotOnto(section, from, drop.index)
                            : progression::copySlot(section, from, drop.index, songMeter, drop.segmentSource);
    return copied ? std::optional(drop.index) : std::nullopt;
}

namespace
{

std::optional<std::size_t> dropWithoutAddingRests(session::Section& section, const std::span<const std::size_t> dragged,
                                                  const RowDrop drop, const bool copying,
                                                  const theory::Meter& songMeter)
{
    if (dragged.size() > 1)
    {
        const auto moveOrCopy = copying ? progression::copySlots : progression::moveSlots;
        return moveOrCopy(section, dragged, drop.index, songMeter, drop.segmentSource);
    }
    const auto moveOrCopy = copying ? copyToDrop : moveToDrop;
    return moveOrCopy(section, dragged.front(), drop, songMeter);
}

} // namespace

std::optional<DropResult> moveOrCopyDragged(session::Section& section, const std::span<const std::size_t> dragged,
                                            const RowDrop drop, const bool copying, const theory::Meter& songMeter)
{
    if (dragged.empty())
    {
        return std::nullopt;
    }
    auto result = section;
    const auto first = dropWithoutAddingRests(result, dragged, drop, copying, songMeter);
    if (!first)
    {
        return std::nullopt;
    }
    auto addedRests = progression::alignMovedSignsToBarLines(result, section, songMeter);
    if (!addedRests)
    {
        return std::nullopt;
    }
    section = std::move(result);
    return DropResult{.first = indexAfterAddedRests(*first, *addedRests), .addedRests = *std::move(addedRests)};
}

bool alignMovedSignsOrRevert(session::Section& section, const session::Section& before, const theory::Meter& songMeter)
{
    if (progression::alignMovedSignsToBarLines(section, before, songMeter))
    {
        return true;
    }
    section = before;
    return false;
}

void resizeFromDragStart(session::Section& section, const session::Section& dragStart,
                         const std::function<void(session::Section&)>& resize, const theory::Meter& songMeter)
{
    auto resized = dragStart;
    resize(resized);
    if (progression::alignMovedSignsToBarLines(resized, dragStart, songMeter))
    {
        section = std::move(resized);
    }
}

namespace
{

template <typename Insert>
progression::SlotRange insertWhatFits(session::Section& section, std::span<const progression::ChordSlot> slots,
                                      const theory::Meter& songMeter, const Insert& insert)
{
    while (true)
    {
        auto result = section;
        const progression::SlotRange inserted = insert(result, slots);
        if (inserted.count == 0)
        {
            return inserted;
        }
        if (progression::alignMovedSignsToBarLines(result, section, songMeter))
        {
            section = std::move(result);
            return inserted;
        }
        slots = slots.first(inserted.count - 1);
    }
}

} // namespace

progression::SlotRange pasteWhatFits(session::Section& section, const std::optional<std::size_t> lastSelected,
                                     const std::span<const progression::ChordSlot> slots,
                                     const theory::Meter& songMeter)
{
    return insertWhatFits(section, slots, songMeter,
                          [&](session::Section& result, const std::span<const progression::ChordSlot> fitting)
                          { return progression::pasteSlots(result, lastSelected, fitting, songMeter); });
}

std::size_t importWhatFits(session::Section& section, const RowDrop drop,
                           const std::span<const progression::ChordSlot> slots, const theory::Meter& songMeter)
{
    const auto insert = [&](session::Section& result, const std::span<const progression::ChordSlot> fitting)
    {
        return progression::SlotRange{
            .first = drop.index,
            .count = progression::insertSlots(result, drop.index, fitting, songMeter, drop.segmentSource)};
    };
    return insertWhatFits(section, slots, songMeter, insert).count;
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
                    const bool copying, const theory::Meter& songMeter)
{
    if (drop.kind == DropKind::Replace)
    {
        return false;
    }
    if (!progression::canInsertSlotsFrom(section, from, copying, songMeter))
    {
        return true;
    }
    auto dropped = section;
    return dropWithoutAddingRests(dropped, from, drop, copying, songMeter) &&
           !progression::alignMovedSignsToBarLines(dropped, section, songMeter);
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
