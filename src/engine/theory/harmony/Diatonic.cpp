// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Diatonic.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::array<std::string_view, 2> kParentScaleIds{"major", "aeolian"};

// A blue note sits a half step between two parent notes, so it passes without changing the chords.
bool fitsParent(const PitchClassSet scale, const PitchClassSet parent)
{
    const auto shared = scale & parent;
    return std::ranges::all_of((scale - parent).pitchClasses(), [&](const std::int32_t pitchClass)
                               { return shared.contains(pitchClass - 1) && shared.contains(pitchClass + 1); });
}

struct ToneRequest
{
    std::int32_t simpleNumber;
    std::vector<std::int32_t> preferredAlterations;
    std::int32_t chordNumber;
};

std::vector<ToneRequest> chordTypeTones(const DiatonicChordType chordType)
{
    std::vector<ToneRequest> tones;
    if (chordType == DiatonicChordType::Sus2)
    {
        tones.push_back({.simpleNumber = 2, .preferredAlterations = {0}, .chordNumber = 2});
    }
    else if (chordType == DiatonicChordType::Sus4)
    {
        tones.push_back({.simpleNumber = 4, .preferredAlterations = {0}, .chordNumber = 4});
    }
    else
    {
        tones.push_back({.simpleNumber = 3, .preferredAlterations = {0, -1}, .chordNumber = 3});
    }
    tones.push_back({.simpleNumber = 5, .preferredAlterations = {0, -1, 1}, .chordNumber = 5});

    if (chordType >= DiatonicChordType::Sevenths && chordType <= DiatonicChordType::Thirteenths)
    {
        tones.push_back({.simpleNumber = 7, .preferredAlterations = {-1, 0, -2}, .chordNumber = 7});
    }
    if (chordType >= DiatonicChordType::Ninths && chordType <= DiatonicChordType::Thirteenths)
    {
        tones.push_back({.simpleNumber = 2, .preferredAlterations = {0, -1, 1}, .chordNumber = 9});
    }
    if (chordType >= DiatonicChordType::Elevenths && chordType <= DiatonicChordType::Thirteenths)
    {
        tones.push_back({.simpleNumber = 4, .preferredAlterations = {0, 1}, .chordNumber = 11});
    }
    if (chordType == DiatonicChordType::Thirteenths)
    {
        tones.push_back({.simpleNumber = 6, .preferredAlterations = {0, -1}, .chordNumber = 13});
    }
    return tones;
}

std::optional<Interval> findTone(const Note root, const std::vector<Note>& notes, const ToneRequest& request)
{
    for (const std::int32_t alteration : request.preferredAlterations)
    {
        for (const auto& note : notes)
        {
            if (const auto interval = intervalBetween(root, note);
                interval.number() == request.simpleNumber && interval.alteration() == alteration)
            {
                return Interval(request.chordNumber, alteration);
            }
        }
    }
    return std::nullopt;
}

std::optional<Chord> stackOn(const Note root, const std::vector<Note>& notes, const std::vector<ToneRequest>& tones)
{
    std::vector formula{kPerfectUnison};
    for (const auto& request : tones)
    {
        const auto tone = findTone(root, notes, request);
        if (!tone)
        {
            return std::nullopt;
        }
        formula.push_back(*tone);
    }
    return Chord(root, formula);
}

std::optional<Note> noteAtDegree(const Scale& scale, const std::int32_t degree)
{
    if (degree < 1 || std::cmp_greater(degree, scale.size()))
    {
        return std::nullopt;
    }
    return scale.noteAt(degree);
}

} // namespace

std::vector<DiatonicChord> diatonicChords(const Scale& scale, const DiatonicChordType chordType)
{
    const auto notes = scale.notes();
    const auto tones = chordTypeTones(chordType);
    std::vector<DiatonicChord> result;
    for (std::size_t index = 0; index < notes.size(); ++index)
    {
        if (auto chord = stackOn(notes[index], notes, tones))
        {
            result.push_back({.degree = static_cast<std::int32_t>(index) + 1, .chord = *std::move(chord)});
        }
    }
    return result;
}

std::optional<Chord> diatonicChord(const Scale& scale, const std::int32_t degree, const DiatonicChordType chordType)
{
    const auto root = noteAtDegree(scale, degree);
    if (!root)
    {
        return std::nullopt;
    }
    return stackOn(*root, scale.notes(), chordTypeTones(chordType));
}

std::vector<const ChordQuality*> qualitiesInScale(const Scale& scale, const std::int32_t degree,
                                                  const Catalogue& catalogue)
{
    const auto note = noteAtDegree(scale, degree);
    if (!note)
    {
        return {};
    }

    const std::int32_t root = note->pitchClass();
    const auto scalePitchClasses = scale.pitchClasses();
    std::vector<const ChordQuality*> result;
    for (const auto& quality : catalogue.qualities())
    {
        if (quality.mask.transposed(root).isSubsetOf(scalePitchClasses))
        {
            result.push_back(&quality);
        }
    }

    std::ranges::stable_sort(result, {}, [](const ChordQuality* quality) { return quality->complexity; });
    return result;
}

// Stacking thirds in a pentatonic leaves most degrees without a triad.
Scale parentScaleOf(const Scale& scale, const Catalogue& catalogue)
{
    if (scale.size() >= kLettersPerOctave)
    {
        return scale;
    }
    for (const auto id : kParentScaleIds)
    {
        if (const auto* type = catalogue.scale(id))
        {
            if (const Scale parent(scale.tonic(), *type); fitsParent(scale.pitchClasses(), parent.pitchClasses()))
            {
                return parent;
            }
        }
    }
    return scale;
}

} // namespace guitarcomposer::theory
