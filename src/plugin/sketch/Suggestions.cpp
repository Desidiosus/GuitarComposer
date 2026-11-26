// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/Suggestions.h"

#include "engine/theory/harmony/Diatonic.h"

#include <ranges>

namespace guitarcomposer::plugin
{

std::vector<ScaleChip> suggestionChips(const theory::Chord& seed, const theory::Scale& scale,
                                       const theory::SuggestionPool pool, const theory::Catalogue& catalogue,
                                       const theory::DisplayOptions& options)
{
    const auto chordScale = theory::chordScaleOf(scale, catalogue);
    return theory::suggestNextChords(seed, scale, pool, catalogue) | std::views::take(kShownIdeas) |
           std::views::transform([&](const theory::Suggestion& suggestion)
                                 { return chipOf(suggestion.chord, scale, chordScale, catalogue, options); }) |
           std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::plugin
