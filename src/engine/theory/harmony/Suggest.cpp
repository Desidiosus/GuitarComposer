// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Suggest.h"

#include "engine/theory/Constants.h"
#include "engine/theory/harmony/Diatonic.h"
#include "engine/theory/pitch/Arithmetic.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/scales/Degrees.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <span>
#include <string_view>
#include <tuple>

namespace guitarcomposer::theory
{
namespace
{

enum class HarmonicFunction : std::uint8_t
{
    Tonic,
    Subdominant,
    Dominant
};

constexpr double kResolvesToTonicScore = 1.0;
constexpr double kBorrowedScore = -1.0;

constexpr std::array kDegreesBorrowedFromMinor{kMediant, kSubdominant, kSubmediant, kSubtonic};
constexpr std::array kDegreesBorrowedFromMajor{kSupertonic, kSubdominant, kDominant};

struct ParallelScale
{
    std::string_view id;
    std::span<const std::int32_t> borrowedDegrees;
};

constexpr ParallelScale kParallelMinor{.id = "aeolian", .borrowedDegrees = kDegreesBorrowedFromMinor};
constexpr ParallelScale kParallelMajor{.id = "major", .borrowedDegrees = kDegreesBorrowedFromMajor};

constexpr std::array kRootMotionScores{0.0, 0.5, 2.0, 1.5, 1.5, 3.0, 0.0, 1.0, 1.5, 1.5, 1.0, 0.5};

constexpr std::array<std::array<double, 3>, 3> kProgressionScores{{
    {1.0, 3.0, 2.0},
    {1.0, 1.0, 3.0},
    {3.0, 1.0, 1.0},
}};

struct Candidate
{
    Suggestion suggestion;
    double score = 0.0;
    bool fromOtherChordType = false;
};

bool hasLeadingTone(const Chord& chord, const Scale& scale)
{
    return chord.pitchClasses().contains(pitchClassOf(scale.tonic().pitchClass() - kMinorSecond.semitones()));
}

HarmonicFunction harmonicFunctionOf(const std::int32_t degree, const Chord& chord, const Scale& scale)
{
    switch (degree)
    {
    case kSupertonic:
    case kSubdominant:
        return HarmonicFunction::Subdominant;
    case kDominant:
    case kLeadingTone:
        return hasLeadingTone(chord, scale) ? HarmonicFunction::Dominant : HarmonicFunction::Subdominant;
    default:
        return HarmonicFunction::Tonic;
    }
}

double progressionScore(const HarmonicFunction from, const HarmonicFunction to)
{
    return kProgressionScores[static_cast<std::size_t>(from)][static_cast<std::size_t>(to)];
}

DiatonicChordType diatonicChordTypeFor(const Chord& seed)
{
    const bool hasSeventh = std::ranges::contains(seed.formula(), kSeventh, &Interval::number);
    return hasSeventh ? DiatonicChordType::Sevenths : DiatonicChordType::Triads;
}

DiatonicChordType otherChordTypeOf(const DiatonicChordType chordType)
{
    return chordType == DiatonicChordType::Triads ? DiatonicChordType::Sevenths : DiatonicChordType::Triads;
}

std::optional<std::int32_t> inScaleDegree(const Chord& seed, const Scale& scale)
{
    if (!scale.isHeptatonic() || !seed.pitchClasses().isSubsetOf(scale.pitchClasses()))
    {
        return std::nullopt;
    }
    return scale.degreeOf(seed.root().pitchClass());
}

double scoreOf(const Suggestion& candidate, const Chord& seed, const std::optional<HarmonicFunction> seedFunction,
               const Scale& scale)
{
    const std::int32_t rootMotion = pitchClassOf(candidate.chord.root().pitchClass() - seed.root().pitchClass());
    double score = kRootMotionScores[static_cast<std::size_t>(rootMotion)];
    if (seedFunction)
    {
        score += progressionScore(*seedFunction, harmonicFunctionOf(candidate.degree, candidate.chord, scale));
        if (seedFunction == HarmonicFunction::Dominant && candidate.degree == kTonic)
        {
            score += kResolvesToTonicScore;
        }
    }
    if (candidate.source == SuggestionSource::Borrowed)
    {
        score += kBorrowedScore;
    }
    return score;
}

auto rankKey(const Candidate& candidate)
{
    const auto& [chord, degree, source] = candidate.suggestion;
    return std::tuple{chord.hasInterval(kDiminishedFifth), candidate.fromOtherChordType, -candidate.score, source,
                      degree};
}

std::vector<Suggestion> suggestionsFrom(const Scale& scale, const DiatonicChordType chordType,
                                        const SuggestionSource source)
{
    std::vector<Suggestion> result;
    for (auto& [degree, chord] : diatonicChords(scale, chordType))
    {
        result.push_back({.chord = std::move(chord), .degree = degree, .source = source});
    }
    return result;
}

std::vector<Suggestion> borrowedSuggestions(const Scale& scale, const DiatonicChordType chordType,
                                            const Catalogue& catalogue)
{
    const bool hasMajorThird = std::ranges::contains(scale.type().formula, kMajorThird);
    const auto& parallel = hasMajorThird ? kParallelMinor : kParallelMajor;
    const auto* parallelType = catalogue.scale(parallel.id);
    if (parallelType == nullptr)
    {
        return {};
    }
    const auto scalePitchClasses = scale.pitchClasses();

    auto result = suggestionsFrom(Scale(scale.tonic(), *parallelType), chordType, SuggestionSource::Borrowed);
    std::erase_if(result,
                  [&](const Suggestion& suggestion)
                  {
                      return !std::ranges::contains(parallel.borrowedDegrees, suggestion.degree) ||
                             suggestion.chord.pitchClasses().isSubsetOf(scalePitchClasses);
                  });
    return result;
}

std::vector<Suggestion> suggestionsInScope(const Scale& scale, const DiatonicChordType chordType,
                                           const SuggestionScope scope, const Catalogue& catalogue)
{
    auto result = suggestionsFrom(scale, chordType, SuggestionSource::Diatonic);
    if (scope == SuggestionScope::Chromatic && scale.isHeptatonic())
    {
        std::ranges::move(borrowedSuggestions(scale, chordType, catalogue), std::back_inserter(result));
    }
    return result;
}

} // namespace

std::vector<Suggestion> suggestNextChords(const Chord& seed, const Scale& songScale, const SuggestionScope scope,
                                          const Catalogue& catalogue)
{
    const Scale scale = parentScaleOf(songScale, catalogue);
    const Chord plainSeed = seed.withoutBass();
    const auto seedPitchClasses = plainSeed.pitchClasses();
    const auto seedFunction =
        inScaleDegree(plainSeed, scale)
            .transform([&](const std::int32_t degree) { return harmonicFunctionOf(degree, plainSeed, scale); });
    const DiatonicChordType seedChordType = diatonicChordTypeFor(plainSeed);

    std::vector<Candidate> candidates;
    for (const DiatonicChordType chordType : {seedChordType, otherChordTypeOf(seedChordType)})
    {
        const bool fromOtherChordType = chordType != seedChordType;
        for (auto& suggestion : suggestionsInScope(scale, chordType, scope, catalogue))
        {
            if (suggestion.chord.pitchClasses() == seedPitchClasses)
            {
                continue;
            }
            const double score = scoreOf(suggestion, plainSeed, seedFunction, scale);
            candidates.push_back(
                {.suggestion = std::move(suggestion), .score = score, .fromOtherChordType = fromOtherChordType});
        }
    }
    std::ranges::stable_sort(candidates, {}, rankKey);

    std::vector<Suggestion> result;
    for (auto& candidate : candidates)
    {
        result.push_back(std::move(candidate.suggestion));
    }
    return result;
}

} // namespace guitarcomposer::theory
