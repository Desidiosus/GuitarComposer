// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/CapoSuggestion.h"

#include "engine/guitar/RepeatedChords.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

std::int32_t fifthsFromC(const theory::Chord& chord)
{
    return std::abs(chord.root().fifths()) + (chord.bass() ? std::abs(chord.bass()->fifths()) : 0);
}

std::vector<std::optional<RankedShape>> bestShapes(const std::vector<theory::Chord>& chords, const Profile& profile,
                                                   const ShapeSources& sources)
{
    return perDistinctChord(chords, [&](const theory::Chord& chord) { return bestShape(chord, profile, sources); });
}

} // namespace

theory::Chord chordUnderCapo(const theory::Chord& sounding, const std::int32_t capo)
{
    if (capo == 0)
    {
        return sounding;
    }
    const auto fingered = sounding.transposed(theory::intervalForSemitones(-capo));
    const std::array candidates{fingered, fingered.transposed(theory::kDiminishedSecond),
                                fingered.transposed(theory::kAugmentedSeventh)};
    return *std::ranges::min_element(candidates, {}, fifthsFromC);
}

bool CapoOption::playable() const
{
    return std::ranges::all_of(shapes, [](const std::optional<RankedShape>& shape) { return shape.has_value(); });
}

std::vector<CapoOption> suggestCapo(const std::vector<theory::Chord>& chords, const Profile& profile,
                                    const ShapeSources& sources, const std::int32_t highestCapo)
{
    const auto usable = profile.clamped();

    std::vector<CapoOption> options;
    for (std::int32_t capo = 0; capo <= std::min(highestCapo, usable.highestFret - 1); ++capo)
    {
        auto atCapo = usable;
        atCapo.capo = capo;
        CapoOption option{.capo = capo,
                          .totalCost = sources.weights.capoFret * capo,
                          .chords = {},
                          .shapes = bestShapes(chords, atCapo, sources)};
        for (const auto& chord : chords)
        {
            option.chords.push_back(chordUnderCapo(chord, capo));
        }
        for (const auto& shape : option.shapes)
        {
            if (shape)
            {
                option.totalCost += shape->score;
            }
        }
        options.push_back(std::move(option));
    }

    std::ranges::stable_sort(options,
                             [](const CapoOption& a, const CapoOption& b)
                             {
                                 if (a.playable() != b.playable())
                                 {
                                     return a.playable();
                                 }
                                 return a.totalCost < b.totalCost;
                             });
    return options;
}

} // namespace guitarcomposer::guitar
