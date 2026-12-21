// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"

#include <span>
#include <vector>

namespace guitarcomposer::session
{

/// Moves \p take so its first note starts where \p recording ends.
/// The notes of \p take are in the order played.
void appendTake(std::vector<analysis::NoteEvent>& recording, std::span<const analysis::NoteEvent> take);

} // namespace guitarcomposer::session
