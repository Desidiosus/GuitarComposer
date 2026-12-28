// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ScaleChips.h"

#include "engine/theory/chords/Naming.h"
#include "engine/theory/harmony/Diatonic.h"
#include "engine/theory/harmony/Roman.h"
#include "engine/theory/pitch/Interval.h"

#include <cstddef>
#include <cstdint>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::size_t kThirdOfTriad = 1;
constexpr std::size_t kFifthOfTriad = 2;

std::vector<theory::Chord> stackedChords(const theory::Scale& chordScale, const theory::DiatonicChordType chordType)
{
    return theory::diatonicChords(chordScale, chordType) | std::views::transform(&theory::DiatonicChord::chord) |
           std::ranges::to<std::vector>();
}

std::vector<theory::Chord> susChords(const theory::Scale& chordScale, const theory::Interval susTone)
{
    return chordScale.notes() |
           std::views::transform(
               [&](const theory::Note root)
               { return theory::Chord(root, {theory::kPerfectUnison, susTone, theory::kPerfectFifth}); }) |
           std::ranges::to<std::vector>();
}

std::vector<theory::Chord> invertedTriads(const theory::Scale& chordScale, const std::size_t bassTone)
{
    return stackedChords(chordScale, theory::DiatonicChordType::Triads) |
           std::views::transform([&](const theory::Chord& triad) { return triad.withBass(triad.notes()[bassTone]); }) |
           std::ranges::to<std::vector>();
}

std::vector<theory::Chord> chordsOfType(const theory::Scale& chordScale, const ScaleChordType chordType)
{
    switch (chordType)
    {
    case ScaleChordType::Triads:
        return stackedChords(chordScale, theory::DiatonicChordType::Triads);
    case ScaleChordType::Sevenths:
        return stackedChords(chordScale, theory::DiatonicChordType::Sevenths);
    case ScaleChordType::Ninths:
        return stackedChords(chordScale, theory::DiatonicChordType::Ninths);
    case ScaleChordType::Elevenths:
        return stackedChords(chordScale, theory::DiatonicChordType::Elevenths);
    case ScaleChordType::Thirteenths:
        return stackedChords(chordScale, theory::DiatonicChordType::Thirteenths);
    case ScaleChordType::Sus2:
        return susChords(chordScale, theory::kMajorSecond);
    case ScaleChordType::Sus4:
        return susChords(chordScale, theory::kPerfectFourth);
    case ScaleChordType::FirstInversion:
        return invertedTriads(chordScale, kThirdOfTriad);
    case ScaleChordType::SecondInversion:
        return invertedTriads(chordScale, kFifthOfTriad);
    }
    return {};
}

} // namespace

std::optional<theory::Scale> chordScaleIn(const std::optional<theory::Scale>& scale, const theory::Catalogue& catalogue)
{
    return scale ? std::optional(theory::parentScaleOf(*scale, catalogue)) : std::nullopt;
}

ScaleChip chipOf(const theory::Chord& chord, const theory::Scale& scale, const theory::Scale& chordScale,
                 const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    return {.chord = chord,
            .name = theory::describeChord(chord, catalogue, options).text,
            .numeral = theory::romanNumeral(chord, chordScale, catalogue, options).parts,
            .fit = scaleFitOf(chord.pitchClasses(), scale)};
}

std::vector<ScaleChip> scaleChips(const theory::Scale& scale, const ScaleChordType chordType,
                                  const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto chordScale = theory::parentScaleOf(scale, catalogue);
    return chordsOfType(chordScale, chordType) |
           std::views::transform([&](const theory::Chord& chord)
                                 { return chipOf(chord, scale, chordScale, catalogue, options); }) |
           std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::plugin
