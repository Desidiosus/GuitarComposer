// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordVariants.h"

#include "engine/theory/chords/Naming.h"
#include "plugin/chords/ScaleFit.h"

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::array<std::string_view, 22> kCommonQualityIds{
    "maj", "m", "5",    "sus2", "sus4", "7sus4", "6",     "m6",  "69",   "7",    "maj7",
    "m7",  "9", "maj9", "m9",   "m11",  "add9",  "madd9", "dim", "dim7", "m7b5", "aug"};

std::vector<theory::Chord> commonChordsOn(const theory::Note root, const theory::Catalogue& catalogue)
{
    std::vector<theory::Chord> chords;
    for (const auto id : kCommonQualityIds)
    {
        if (const auto* quality = catalogue.quality(id))
        {
            chords.emplace_back(root, quality->formula);
        }
    }
    return chords;
}

} // namespace

std::vector<ScaleChip> chordVariants(const theory::Chord& chord, const std::optional<theory::Scale>& scale,
                                     const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto ownVariant = chord.withoutBass();
    auto chords = commonChordsOn(chord.root(), catalogue);
    if (!std::ranges::contains(chords, ownVariant))
    {
        chords.push_back(ownVariant);
    }
    const auto chordScale = chordScaleIn(scale, catalogue);
    std::vector<ScaleChip> variants;
    for (const auto& variant : chords)
    {
        auto chip = scale ? chipOf(variant, *scale, *chordScale, catalogue, options)
                          : ScaleChip{.chord = variant,
                                      .name = theory::describeChord(variant, catalogue, options).text,
                                      .numeral = {},
                                      .fit = ScaleFit::Inside};
        if (chip.fit != ScaleFit::Outside || variant == ownVariant)
        {
            variants.push_back(std::move(chip));
        }
    }
    std::ranges::stable_sort(variants, {}, &ScaleChip::fit);
    return variants;
}

} // namespace guitarcomposer::plugin
