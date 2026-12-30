// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/ChordSlot.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <span>
#include <vector>

namespace guitarcomposer::progression::detail
{

bool insertSlotsUnchecked(session::Section& section, InsertPoint target, std::span<const ChordSlot> slots);
std::vector<std::size_t> indicesInRange(const session::Section& section, std::span<const std::size_t> indices);
/// Returns the erased indices. The other slots of \p indices leave a rest behind.
std::vector<std::size_t> removeSlots(session::Section& section, std::span<const std::size_t> indices);
/// \p erased is sorted ascending.
std::size_t indexAfterErasing(std::size_t index, std::span<const std::size_t> erased);
bool moveLeavesSlotsInPlace(const session::Section& section, std::span<const std::size_t> moved, InsertPoint target);
/// The index of \p target counts the \p erased slots, and the index of the result doesn't.
/// An insert at the result goes into the same segment as \p target, unless removing the slots emptied it.
InsertPoint insertPointAfterRemoving(const session::Section& section, const session::Section& sectionWithoutMovedSlots,
                                     std::span<const std::size_t> erased, InsertPoint target);
bool canLengthenBy(const session::Section& section, double beats, const theory::Meter& songMeter);

} // namespace guitarcomposer::progression::detail
