// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/chords/ScaleChips.h"

#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

/// Includes \p chord itself, without its bass.
std::vector<ScaleChip> chordVariants(const theory::Chord& chord, const std::optional<theory::Scale>& scale,
                                     const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

} // namespace guitarcomposer::plugin
