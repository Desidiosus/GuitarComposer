// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChips.h"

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

std::vector<theory::Chord> stackedChords(const theory::Scale& chordScale, const theory::Stack stack)
{
    return theory::diatonicChords(chordScale, stack) | std::views::transform(&theory::DiatonicChord::chord) |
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
    return stackedChords(chordScale, theory::Stack::Triads) |
           std::views::transform([&](const theory::Chord& triad) { return triad.withBass(triad.notes()[bassTone]); }) |
           std::ranges::to<std::vector>();
}

std::vector<theory::Chord> chordsInColour(const theory::Scale& chordScale, const ScaleColour colour)
{
    switch (colour)
    {
    case ScaleColour::Triads:
        return stackedChords(chordScale, theory::Stack::Triads);
    case ScaleColour::Sevenths:
        return stackedChords(chordScale, theory::Stack::Sevenths);
    case ScaleColour::Ninths:
        return stackedChords(chordScale, theory::Stack::Ninths);
    case ScaleColour::Elevenths:
        return stackedChords(chordScale, theory::Stack::Elevenths);
    case ScaleColour::Thirteenths:
        return stackedChords(chordScale, theory::Stack::Thirteenths);
    case ScaleColour::Sus2:
        return susChords(chordScale, theory::kMajorSecond);
    case ScaleColour::Sus4:
        return susChords(chordScale, theory::kPerfectFourth);
    case ScaleColour::FirstInversion:
        return invertedTriads(chordScale, kThirdOfTriad);
    case ScaleColour::SecondInversion:
        return invertedTriads(chordScale, kFifthOfTriad);
    }
    return {};
}

} // namespace

ScaleChip chipOf(const theory::Chord& chord, const theory::Scale& scale, const theory::Scale& chordScale,
                 const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    return {.chord = chord,
            .name = theory::describeChord(chord, catalogue, options).text,
            .numeral = theory::romanNumeral(chord, chordScale, catalogue, options).parts,
            .fit = scaleFitOf(chord.pitchClasses(), scale)};
}

std::vector<ScaleChip> scaleChips(const theory::Scale& scale, const ScaleColour colour,
                                  const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto chordScale = theory::chordScaleOf(scale, catalogue);
    return chordsInColour(chordScale, colour) |
           std::views::transform([&](const theory::Chord& chord)
                                 { return chipOf(chord, scale, chordScale, catalogue, options); }) |
           std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::plugin
