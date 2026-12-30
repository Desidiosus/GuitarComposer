// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/SectionEdit.h"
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
/// Several dragged slots are always inserted, whatever the kind of \p drop.
progression::SectionEdit slotDropEdit(std::span<const std::size_t> dragged, RowDrop drop, bool copying);
void resizeFromDragStart(session::Section& section, const session::Section& dragStart,
                         const std::function<void(session::Section&)>& resize);
/// \p sign can stay where it is even when that is inside a bar.
SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, float x);
void moveSign(session::Section& section, SignPosition target);

} // namespace guitarcomposer::plugin
