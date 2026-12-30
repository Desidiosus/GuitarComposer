// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/ChordSlot.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>

namespace guitarcomposer::progression::detail
{

bool insertSlotUnchecked(session::Section& section, std::size_t index, ChordSlot slot, SegmentSource segmentSource);
bool canLengthenBy(const session::Section& section, double beats, const theory::Meter& songMeter);

} // namespace guitarcomposer::progression::detail
