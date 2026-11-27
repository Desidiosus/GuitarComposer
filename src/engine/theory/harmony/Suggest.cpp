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

enum class FunctionGroup : std::uint8_t
{
    Rest,
    Lift,
    Pull
};

constexpr double kResolvesHomeScore = 1.0;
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

constexpr std::array<std::array<double, 3>, 3> kFlowScores{{
    {1.0, 3.0, 2.0},
    {1.0, 1.0, 3.0},
    {3.0, 1.0, 1.0},
}};

struct Candidate
{
    Suggestion suggestion;
    double score = 0.0;
    bool fromOtherStack = false;
};

bool hasLeadingTone(const Chord& chord, const Scale& scale)
{
    return chord.pitchClasses().contains(pitchClassOf(scale.tonic().pitchClass() - kMinorSecond.semitones()));
}

FunctionGroup functionGroupOf(const std::int32_t degree, const Chord& chord, const Scale& scale)
{
    switch (degree)
    {
    case kSupertonic:
    case kSubdominant:
        return FunctionGroup::Lift;
    case kDominant:
    case kLeadingTone:
        return hasLeadingTone(chord, scale) ? FunctionGroup::Pull : FunctionGroup::Lift;
    default:
        return FunctionGroup::Rest;
    }
}

double flowScore(const FunctionGroup from, const FunctionGroup to)
{
    return kFlowScores[static_cast<std::size_t>(from)][static_cast<std::size_t>(to)];
}

Stack stackFor(const Chord& seed)
{
    const bool hasSeventh = std::ranges::contains(seed.formula(), kSeventh, &Interval::number);
    return hasSeventh ? Stack::Sevenths : Stack::Triads;
}

Stack otherStackOf(const Stack stack)
{
    return stack == Stack::Triads ? Stack::Sevenths : Stack::Triads;
}

std::optional<std::int32_t> inScaleDegree(const Chord& seed, const Scale& scale)
{
    if (!scale.isHeptatonic() || !seed.pitchClasses().isSubsetOf(scale.pitchClasses()))
    {
        return std::nullopt;
    }
    return scale.degreeOf(seed.root().pitchClass());
}

double scoreOf(const Suggestion& candidate, const Chord& seed, const std::optional<FunctionGroup> seedGroup,
               const Scale& scale)
{
    const std::int32_t rootMotion = pitchClassOf(candidate.chord.root().pitchClass() - seed.root().pitchClass());
    double score = kRootMotionScores[static_cast<std::size_t>(rootMotion)];
    if (seedGroup)
    {
        score += flowScore(*seedGroup, functionGroupOf(candidate.degree, candidate.chord, scale));
        if (seedGroup == FunctionGroup::Pull && candidate.degree == kTonic)
        {
            score += kResolvesHomeScore;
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
    return std::tuple{chord.hasInterval(kDiminishedFifth), candidate.fromOtherStack, -candidate.score, source, degree};
}

std::vector<Suggestion> suggestionsFrom(const Scale& scale, const Stack stack, const SuggestionSource source)
{
    std::vector<Suggestion> result;
    for (auto& [degree, chord] : diatonicChords(scale, stack))
    {
        result.push_back({.chord = std::move(chord), .degree = degree, .source = source});
    }
    return result;
}

std::vector<Suggestion> borrowedSuggestions(const Scale& scale, const Stack stack, const Catalogue& catalogue)
{
    const bool hasMajorThird = std::ranges::contains(scale.type().formula, kMajorThird);
    const auto& parallel = hasMajorThird ? kParallelMinor : kParallelMajor;
    const auto* parallelType = catalogue.scale(parallel.id);
    if (parallelType == nullptr)
    {
        return {};
    }
    const auto scalePitchClasses = scale.pitchClasses();

    auto result = suggestionsFrom(Scale(scale.tonic(), *parallelType), stack, SuggestionSource::Borrowed);
    std::erase_if(result,
                  [&](const Suggestion& suggestion)
                  {
                      return !std::ranges::contains(parallel.borrowedDegrees, suggestion.degree) ||
                             suggestion.chord.pitchClasses().isSubsetOf(scalePitchClasses);
                  });
    return result;
}

std::vector<Suggestion> poolSuggestions(const Scale& scale, const Stack stack, const SuggestionPool pool,
                                        const Catalogue& catalogue)
{
    auto result = suggestionsFrom(scale, stack, SuggestionSource::Diatonic);
    if (pool == SuggestionPool::Chromatic && scale.isHeptatonic())
    {
        std::ranges::move(borrowedSuggestions(scale, stack, catalogue), std::back_inserter(result));
    }
    return result;
}

} // namespace

std::vector<Suggestion> suggestNextChords(const Chord& seed, const Scale& songScale, const SuggestionPool pool,
                                          const Catalogue& catalogue)
{
    const Scale scale = chordScaleOf(songScale, catalogue);
    const Chord plainSeed = seed.withoutBass();
    const auto seedPitchClasses = plainSeed.pitchClasses();
    const auto seedGroup =
        inScaleDegree(plainSeed, scale)
            .transform([&](const std::int32_t degree) { return functionGroupOf(degree, plainSeed, scale); });
    const Stack seedStack = stackFor(plainSeed);

    std::vector<Candidate> candidates;
    for (const Stack stack : {seedStack, otherStackOf(seedStack)})
    {
        const bool fromOtherStack = stack != seedStack;
        for (auto& suggestion : poolSuggestions(scale, stack, pool, catalogue))
        {
            if (suggestion.chord.pitchClasses() == seedPitchClasses)
            {
                continue;
            }
            const double score = scoreOf(suggestion, plainSeed, seedGroup, scale);
            candidates.push_back(
                {.suggestion = std::move(suggestion), .score = score, .fromOtherStack = fromOtherStack});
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
