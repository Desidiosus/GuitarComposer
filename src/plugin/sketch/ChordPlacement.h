// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/sketch/ChordRowLayout.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, RowDrop drop, const sketch::SketchChord& chord,
                       const analysis::Meter& songMeter);
/// Returns the slot the chord landed in.
std::optional<std::size_t> moveToDrop(sketch::Section& section, std::size_t from, RowDrop drop);
std::optional<std::size_t> copyToDrop(sketch::Section& section, std::size_t from, RowDrop drop);
struct DragLanding
{
    std::size_t first = 0;
    /// Rests added to keep moved repeat signs on bar lines, in ascending order
    std::vector<std::size_t> rests;
};

/// Places the dragged slots as a finished drag does. \p dragged is sorted ascending. A drop on several slots inserts.
std::optional<DragLanding> placeDragged(sketch::Section& section, std::span<const std::size_t> dragged, RowDrop drop,
                                        bool copying, const analysis::Meter& songMeter);
/// Where a slot that was at \p index ends up once \p rests are added.
std::size_t indexAfterRests(std::size_t index, std::span<const std::size_t> rests);
bool isDropBlocked(const sketch::Section& section, std::span<const std::size_t> from, RowDrop drop, bool copying);

} // namespace guitarcomposer::plugin
