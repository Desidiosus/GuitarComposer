// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordRowLayout.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

bool dropChord(session::Section& section, RowDrop drop, const progression::Chord& chord,
               const theory::Meter& songMeter);
/// Returns the slot the chord ends up in.
std::optional<std::size_t> moveToDrop(session::Section& section, std::size_t from, RowDrop drop);
std::optional<std::size_t> copyToDrop(session::Section& section, std::size_t from, RowDrop drop);
struct DropResult
{
    std::size_t first = 0;
    /// Rests added to keep moved repeat signs on bar lines, in ascending order
    std::vector<std::size_t> addedRests;
};

/// Moves or copies the dragged slots as a finished drag does. \p dragged is sorted ascending. A drop on several slots
/// inserts.
std::optional<DropResult> moveOrCopyDragged(session::Section& section, std::span<const std::size_t> dragged,
                                            RowDrop drop, bool copying, const theory::Meter& songMeter);
/// Where a slot that was at \p index ends up once \p addedRests are added.
std::size_t indexAfterAddedRests(std::size_t index, std::span<const std::size_t> addedRests);
/// \p sign can stay where it is even when that is inside a bar.
SignPosition nearestSignPosition(const ChordRowLayout& layout, const session::Section& section,
                                 const theory::Meter& songMeter, const RowSign& sign, float x);
void moveSign(session::Section& section, SignPosition target);
bool isDropRejected(const session::Section& section, std::span<const std::size_t> from, RowDrop drop, bool copying);

} // namespace guitarcomposer::plugin
