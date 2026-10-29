// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Suggest.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Diatonic.h"
#include "engine/theory/Interval.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>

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

constexpr int kTonic = 1;
constexpr int kSeventh = 7;
constexpr double kResolvesHomeScore = 1.0;
constexpr double kBorrowedScore = -1.0;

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
    bool hasFlatFive = suggestion.chord.hasInterval(kDiminishedFifth);
};

FunctionGroup functionGroupOf(const int degree)
{
    switch (degree)
    {
    case 2:
    case 4:
        return FunctionGroup::Lift;
    case 5:
    case 7:
        return FunctionGroup::Pull;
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
    const bool hasSeventh = std::ranges::any_of(seed.formula(), [](const Interval& interval)
                                                { return interval.number() == kSeventh; });
    return hasSeventh ? Stack::Sevenths : Stack::Triads;
}

std::optional<int> inScaleDegree(const Chord& seed, const Scale& scale)
{
    if (!scale.isHeptatonic() || !seed.pitchClasses().isSubsetOf(scale.pitchClasses()))
    {
        return std::nullopt;
    }
    return scale.degreeOf(seed.root().pitchClass());
}

double scoreOf(const Suggestion& candidate, const Chord& seed, const std::optional<int> seedDegree)
{
    const int rootMotion =
        positiveModulo(candidate.chord.root().pitchClass() - seed.root().pitchClass(), kSemitonesPerOctave);
    double score = kRootMotionScores[static_cast<std::size_t>(rootMotion)];
    if (seedDegree)
    {
        const auto from = functionGroupOf(*seedDegree);
        score += flowScore(from, functionGroupOf(candidate.degree));
        if (from == FunctionGroup::Pull && candidate.degree == kTonic)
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

bool ranksBefore(const Candidate& left, const Candidate& right)
{
    if (left.hasFlatFive != right.hasFlatFive)
    {
        return right.hasFlatFive;
    }
    if (left.score != right.score)
    {
        return left.score > right.score;
    }
    if (left.suggestion.source != right.suggestion.source)
    {
        return left.suggestion.source < right.suggestion.source;
    }
    return left.suggestion.degree < right.suggestion.degree;
}

} // namespace

std::vector<Suggestion> suggestNextChords(const Chord& seed, const Scale& scale,
                                          [[maybe_unused]] const SuggestionPool pool,
                                          [[maybe_unused]] const Catalogue& catalogue)
{
    const Chord plainSeed = seed.withoutBass();
    const auto seedPitchClasses = plainSeed.pitchClasses();
    const auto seedDegree = inScaleDegree(plainSeed, scale);

    std::vector<Candidate> candidates;
    for (auto& [degree, chord] : diatonicChords(scale, stackFor(plainSeed)))
    {
        if (chord.pitchClasses().isSubsetOf(seedPitchClasses))
        {
            continue;
        }
        const Suggestion suggestion{.chord = std::move(chord), .degree = degree};
        candidates.push_back({.suggestion = suggestion, .score = scoreOf(suggestion, plainSeed, seedDegree)});
    }
    std::ranges::stable_sort(candidates, ranksBefore);

    std::vector<Suggestion> result;
    for (auto& candidate : candidates)
    {
        result.push_back(std::move(candidate.suggestion));
    }
    return result;
}

} // namespace guitarcomposer::theory
