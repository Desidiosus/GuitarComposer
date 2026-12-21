// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordRowLayout.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <span>

namespace guitarcomposer::plugin
{

/// Several chords are inserted one bar each, whatever the kind of \p drop. The last ones are left out if they don't
/// fit.
std::optional<progression::SlotRange> dropChords(session::Section& section, RowDrop drop,
                                                 std::span<const progression::Chord> chords,
                                                 const theory::Meter& songMeter);
/// Returns the slot the chord ends up in.
std::optional<std::size_t> moveToDrop(session::Section& section, std::size_t from, RowDrop drop,
                                      const theory::Meter& songMeter);
std::optional<std::size_t> copyToDrop(session::Section& section, std::size_t from, RowDrop drop,
                                      const theory::Meter& songMeter);
/// \p dragged is sorted ascending. Several dragged slots are always inserted, whatever the kind of \p drop.
/// Returns where the first dropped slot ends up.
std::optional<std::size_t> moveOrCopyDragged(session::Section& section, std::span<const std::size_t> dragged,
                                             RowDrop drop, bool copying, const theory::Meter& songMeter);
void resizeFromDragStart(session::Section& section, const session::Section& dragStart,
                         const std::function<void(session::Section&)>& resize);
/// \p sign can stay where it is even when that is inside a bar.
SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, float x);
void moveSign(session::Section& section, SignPosition target);
bool isDropRejected(const session::Section& section, std::span<const std::size_t> dragged, RowDrop drop, bool copying,
                    const theory::Meter& songMeter);

} // namespace guitarcomposer::plugin
