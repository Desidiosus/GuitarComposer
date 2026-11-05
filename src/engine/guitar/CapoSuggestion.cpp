// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/CapoSuggestion.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

std::int32_t distanceFromC(const theory::Chord& chord)
{
    return std::abs(chord.root().fifths()) + (chord.bass() ? std::abs(chord.bass()->fifths()) : 0);
}

std::vector<std::optional<RankedShape>> bestShapes(const std::vector<theory::Chord>& chords, const Profile& profile,
                                                   const ShapeSources& sources)
{
    std::vector<std::optional<RankedShape>> shapes;
    for (auto chord = chords.begin(); chord != chords.end(); ++chord)
    {
        const auto earlier = std::find(chords.begin(), chord, *chord);
        shapes.push_back(earlier != chord ? shapes[static_cast<std::size_t>(earlier - chords.begin())]
                                          : bestShape(*chord, profile, sources));
    }
    return shapes;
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
    return *std::ranges::min_element(candidates, {}, distanceFromC);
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
                          .total = sources.weights.capoFret * capo,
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
                option.total += shape->score;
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
                                 return a.total < b.total;
                             });
    return options;
}

} // namespace guitarcomposer::guitar
