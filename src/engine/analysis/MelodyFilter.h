// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/SoundingNotes.h"

#include <span>
#include <vector>

namespace guitarcomposer::analysis
{

/// \p notes must be in start order.
std::vector<SoundingNote> withoutMelody(std::span<const SoundingNote> notes);

} // namespace guitarcomposer::analysis
