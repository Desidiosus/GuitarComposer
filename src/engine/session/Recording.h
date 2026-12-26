// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/theory/time/Meter.h"

#include <span>
#include <vector>

namespace guitarcomposer::session
{

/// Moves \p take so its first note starts on the next bar line after \p recording.
/// The notes of \p take are in the order played.
void appendTake(std::vector<analysis::NoteEvent>& recording, std::span<const analysis::NoteEvent> take,
                const theory::Meter& songMeter);

} // namespace guitarcomposer::session
