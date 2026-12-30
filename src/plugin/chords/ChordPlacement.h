// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/SectionEdit.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordRowLayout.h"

#include <cstddef>
#include <functional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

/// Several chords are always inserted, whatever the kind of \p drop.
progression::SectionEdit chordDropEdit(std::vector<progression::Chord> chords, RowDrop drop);
/// Several dragged slots are always inserted, whatever the kind of \p drop.
progression::SectionEdit slotDropEdit(std::span<const std::size_t> dragged, RowDrop drop, bool copying);
void resizeFromDragStart(session::Section& section, const session::Section& dragStart,
                         const std::function<void(session::Section&)>& resize);
/// \p sign can stay where it is even when that is inside a bar.
SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, float x);
void moveSign(session::Section& section, SignPosition target);

} // namespace guitarcomposer::plugin
