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

bool insertSlotUnchecked(session::Section& section, std::size_t index, ChordSlot slot, SegmentSource segmentSource);
std::vector<std::size_t> indicesInRange(const session::Section& section, std::span<const std::size_t> indices);
/// Returns the erased indices. The other slots of \p indices leave a rest behind.
std::vector<std::size_t> removeSlots(session::Section& section, std::span<const std::size_t> indices);
bool canLengthenBy(const session::Section& section, double beats, const theory::Meter& songMeter);

} // namespace guitarcomposer::progression::detail
