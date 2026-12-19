// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, const RowDrop drop, const sketch::SketchChord& chord,
                       const analysis::Meter& songMeter)
{
    if (drop.kind == DropKind::Insert)
    {
        return sketch::insertChord(section, drop.index, chord, songMeter);
    }
    return sketch::replaceChord(section, drop.index, chord);
}

std::optional<std::size_t> moveToDrop(sketch::Section& section, const std::size_t from, const RowDrop drop)
{
    if (drop.kind == DropKind::Replace)
    {
        return sketch::moveSlotOnto(section, from, drop.index);
    }
    return sketch::moveSlot(section, from, drop.index) ? std::optional(drop.index) : std::nullopt;
}

std::optional<std::size_t> copyToDrop(sketch::Section& section, const std::size_t from, const RowDrop drop)
{
    const bool copied = drop.kind == DropKind::Replace ? sketch::copySlotOnto(section, from, drop.index)
                                                       : sketch::copySlot(section, from, drop.index);
    return copied ? std::optional(drop.index) : std::nullopt;
}

bool isDropBlocked(const sketch::Section& section, const std::span<const std::size_t> from, const RowDrop drop,
                   const bool copying)
{
    return drop.kind == DropKind::Insert && !sketch::canInsertSlotsFrom(section, from, copying);
}

} // namespace guitarcomposer::plugin
