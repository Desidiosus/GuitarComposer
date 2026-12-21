// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

#include "engine/sketch/Repeat.h"

#include <utility>

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, const RowDrop drop, const sketch::SketchChord& chord,
                       const theory::Meter& songMeter)
{
    if (drop.kind == DropKind::Insert)
    {
        return sketch::insertChord(section, drop.index, chord, songMeter, drop.segmentSource);
    }
    return sketch::replaceChord(section, drop.index, chord);
}

std::optional<std::size_t> moveToDrop(sketch::Section& section, const std::size_t from, const RowDrop drop)
{
    if (drop.kind == DropKind::Replace)
    {
        return sketch::moveSlotOnto(section, from, drop.index);
    }
    return sketch::moveSlot(section, from, drop.index, drop.segmentSource) ? std::optional(drop.index) : std::nullopt;
}

std::optional<std::size_t> copyToDrop(sketch::Section& section, const std::size_t from, const RowDrop drop)
{
    const bool copied = drop.kind == DropKind::Replace
                            ? sketch::copySlotOnto(section, from, drop.index)
                            : sketch::copySlot(section, from, drop.index, drop.segmentSource);
    return copied ? std::optional(drop.index) : std::nullopt;
}

namespace
{

std::optional<std::size_t> placeWithoutRests(sketch::Section& section, const std::span<const std::size_t> dragged,
                                             const RowDrop drop, const bool copying)
{
    if (dragged.size() > 1)
    {
        const auto place = copying ? sketch::copySlots : sketch::moveSlots;
        return place(section, dragged, drop.index, drop.segmentSource);
    }
    const auto place = copying ? copyToDrop : moveToDrop;
    return place(section, dragged.front(), drop);
}

} // namespace

std::optional<DropResult> placeDragged(sketch::Section& section, const std::span<const std::size_t> dragged,
                                       const RowDrop drop, const bool copying, const theory::Meter& songMeter)
{
    if (dragged.empty())
    {
        return std::nullopt;
    }
    const auto before = section;
    const auto first = placeWithoutRests(section, dragged, drop, copying);
    if (!first)
    {
        return std::nullopt;
    }
    auto addedRests = sketch::alignMovedSignsToBarLines(section, before, songMeter);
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

bool isDropRejected(const sketch::Section& section, const std::span<const std::size_t> from, const RowDrop drop,
                    const bool copying)
{
    return drop.kind == DropKind::Insert && !sketch::canInsertSlotsFrom(section, from, copying);
}

} // namespace guitarcomposer::plugin
