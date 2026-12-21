// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/Ranking.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <ranges>

namespace guitarcomposer::guitar
{
namespace
{

constexpr std::int32_t kDyadRootStrings = 2;

class CostAccumulator
{
  public:
    explicit CostAccumulator(std::vector<ScoreTerm>* terms) : terms_(terms) {}

    void add(const std::string_view name, const double cost)
    {
        total += cost;
        if (terms_ != nullptr && cost != 0.0)
        {
            terms_->push_back({.name = name, .cost = cost});
        }
    }

    double total = 0.0;

  private:
    std::vector<ScoreTerm>* terms_;
};

std::int32_t sharedFingerCount(const Fingering& fingering)
{
    return static_cast<std::int32_t>(
        std::ranges::count_if(fingering.barres, [](const Barre& barre) { return barre.finger != 1; }));
}

std::int32_t fretsOutside(const Shape& shape, const Profile& profile)
{
    const auto& fretRange = profile.preferences.fretRange;
    if (!fretRange)
    {
        return 0;
    }
    const std::int32_t low = profile.capo + shape.lowestFret().value_or(0);
    const std::int32_t high = profile.capo + shape.highestFret().value_or(0);
    return std::max(0, fretRange->low - low) + std::max(0, high - fretRange->high);
}

std::int32_t fretsAboveNut(const Shape& shape)
{
    return std::max(0, shape.lowestFret().value_or(1) - 1);
}

bool isRoot(const theory::Interval interval)
{
    return interval.pitchClassOffset() == 0;
}

void addDifficultyTerms(CostAccumulator& costs, const Shape& shape, const Fingering& fingering,
                        const RankingWeights& weights)
{
    costs.add("span", weights.spanFret * std::max(0, shape.span() - 1));
    costs.add("fingers", weights.finger * fingering.fingerCount());
    costs.add("index barre", fingering.hasIndexBarre() ? weights.indexBarre : 0.0);
    costs.add("shared fingers", weights.sharedFinger * sharedFingerCount(fingering));
    costs.add("muted inner strings", weights.innerMutedString * shape.innerMutedCount());
    costs.add("position", weights.positionFret * fretsAboveNut(shape));
}

// Power chords and other dyads are played with the root on one of the lowest strings.
// Their muted strings belong at the top.
void addMutedOuterStrings(CostAccumulator& costs, const Shape& shape, const ShapeTraits& traits,
                          const RankingWeights& weights)
{
    if (traits.dyad)
    {
        costs.add("high bass string",
                  weights.dyadHighBassString * std::max(0, shape.mutedBassCount() - (kDyadRootStrings - 1)));
    }
    else
    {
        costs.add("muted top strings", weights.mutedTopString * shape.mutedTopCount());
    }
}

ShapeScore score(const Shape& shape, const Fingering& fingering, const ShapeTraits& traits, const Profile& profile,
                 const RankingWeights& weights, std::vector<ScoreTerm>* breakdown)
{
    CostAccumulator costs(breakdown);
    addDifficultyTerms(costs, shape, fingering, weights);
    const double difficulty = costs.total;

    costs.add("root not in bass", traits.rootInBass ? 0.0 : weights.rootNotInBass);
    const auto omittedRoots = std::ranges::count_if(traits.omitted, isRoot);
    const auto omittedTones = std::ssize(traits.omitted) - omittedRoots;
    costs.add("omitted tones", weights.omittedTone * static_cast<double>(omittedTones));
    costs.add("omitted root", omittedRoots > 0 ? weights.omittedRoot : 0.0);
    costs.add("unplayed strings", weights.unplayedString * (shape.stringCount() - shape.soundingCount()));
    addMutedOuterStrings(costs, shape, traits, weights);
    costs.add("away from the nut", weights.nutDistanceFret * fretsAboveNut(shape));
    costs.add("fret range", weights.fretOutsideRange * fretsOutside(shape, profile));
    costs.add("familiar", traits.familiarity == Familiarity::Familiar ? -weights.familiar : 0.0);
    costs.add("known", traits.familiarity == Familiarity::Known ? -weights.known : 0.0);
    return {.difficulty = difficulty, .score = costs.total};
}

} // namespace

bool isDyad(const theory::ChordTones& tones)
{
    return tones.allowed.size() <= kDyadTones;
}

ShapeScore scoreShape(const Shape& shape, const Fingering& fingering, const ShapeTraits& traits, const Profile& profile,
                      const RankingWeights& weights)
{
    return score(shape, fingering, traits, profile, weights, nullptr);
}

double shapeDifficulty(const Shape& shape, const Fingering& fingering, const RankingWeights& weights)
{
    CostAccumulator costs(nullptr);
    addDifficultyTerms(costs, shape, fingering, weights);
    return costs.total;
}

RankedShape rankShape(const Shape& shape, const Fingering& fingering, const ShapeTraits& traits, const Profile& profile,
                      const RankingWeights& weights)
{
    std::vector<ScoreTerm> breakdown;
    const auto [difficulty, scoreValue] = score(shape, fingering, traits, profile, weights, &breakdown);
    return RankedShape{.shape = shape,
                       .fingering = fingering,
                       .traits = traits,
                       .difficulty = difficulty,
                       .level = difficultyLevel(difficulty, weights),
                       .score = scoreValue,
                       .breakdown = std::move(breakdown)};
}

Difficulty difficultyLevel(const double difficulty, const RankingWeights& weights)
{
    if (difficulty <= weights.easyMaxDifficulty)
    {
        return Difficulty::Easy;
    }
    if (difficulty <= weights.mediumMaxDifficulty)
    {
        return Difficulty::Medium;
    }
    if (difficulty <= weights.hardMaxDifficulty)
    {
        return Difficulty::Hard;
    }
    return Difficulty::VeryHard;
}

} // namespace guitarcomposer::guitar
