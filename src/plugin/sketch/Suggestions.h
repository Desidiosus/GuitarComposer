// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/harmony/Suggest.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/sketch/ScaleChips.h"

#include <cstddef>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr std::size_t kShownIdeas = 8;

std::vector<ScaleChip> suggestionChips(const theory::Chord& seed, const theory::Scale& scale,
                                       theory::SuggestionPool pool, const theory::Catalogue& catalogue,
                                       const theory::DisplayOptions& options);

} // namespace guitarcomposer::plugin
