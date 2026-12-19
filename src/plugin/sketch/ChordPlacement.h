// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/sketch/ChordRowLayout.h"

#include <cstddef>
#include <optional>
#include <span>

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, RowDrop drop, const sketch::SketchChord& chord,
                       const analysis::Meter& songMeter);
/// Returns the slot the chord landed in.
std::optional<std::size_t> moveToDrop(sketch::Section& section, std::size_t from, RowDrop drop);
std::optional<std::size_t> copyToDrop(sketch::Section& section, std::size_t from, RowDrop drop);
bool isDropBlocked(const sketch::Section& section, std::span<const std::size_t> from, RowDrop drop, bool copying);

} // namespace guitarcomposer::plugin
