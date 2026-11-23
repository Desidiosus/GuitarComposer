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

class Tally
{
  public:
    explicit Tally(std::vector<ScoreTerm>* terms) : terms_(terms) {}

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

bool againstStyle(const Shape& shape, const ShapeStyle style)
{
    switch (style)
    {
    case ShapeStyle::Open:
        return !shape.usesOpenStrings();
    case ShapeStyle::Barre:
        return shape.usesOpenStrings();
    case ShapeStyle::Either:
        break;
    }
    return false;
}

std::int32_t fretsOutside(const Shape& shape, const Profile& profile)
{
    const auto& region = profile.preferences.region;
    if (!region)
    {
        return 0;
    }
    const std::int32_t low = profile.capo + shape.lowestFret().value_or(0);
    const std::int32_t high = profile.capo + shape.highestFret().value_or(0);
    return std::max(0, region->low - low) + std::max(0, high - region->high);
}

std::int32_t fretsAboveNut(const Shape& shape)
{
    return std::max(0, shape.lowestFret().value_or(1) - 1);
}

bool isRoot(const theory::Interval interval)
{
    return interval.pitchClassOffset() == 0;
}

void addDifficultyTerms(Tally& tally, const Shape& shape, const Fingering& fingering, const RankingWeights& weights)
{
    tally.add("span", weights.spanFret * std::max(0, shape.span() - 1));
    tally.add("fingers", weights.finger * fingering.fingerCount());
    tally.add("index barre", fingering.hasIndexBarre() ? weights.indexBarre : 0.0);
    tally.add("shared fingers", weights.sharedFinger * sharedFingerCount(fingering));
    tally.add("muted inner strings", weights.innerMutedString * shape.innerMutedCount());
    tally.add("position", weights.positionFret * fretsAboveNut(shape));
}

// Power chords and other dyads are played with the root on one of the lowest strings.
// Their muted strings belong at the top.
void addMutedOuterStrings(Tally& tally, const Shape& shape, const ShapeFacts& facts, const RankingWeights& weights)
{
    if (facts.dyad)
    {
        tally.add("high bass string",
                  weights.dyadHighBassString * std::max(0, shape.mutedBassCount() - (kDyadRootStrings - 1)));
    }
    else
    {
        tally.add("muted top strings", weights.mutedTopString * shape.mutedTopCount());
    }
}

ShapeScore score(const Shape& shape, const Fingering& fingering, const ShapeFacts& facts, const Profile& profile,
                 const RankingWeights& weights, std::vector<ScoreTerm>* breakdown)
{
    Tally tally(breakdown);
    addDifficultyTerms(tally, shape, fingering, weights);
    const double difficulty = tally.total;

    tally.add("root not in bass", facts.rootInBass ? 0.0 : weights.rootNotInBass);
    const auto omittedRoots = std::ranges::count_if(facts.omitted, isRoot);
    const auto omittedTones = std::ssize(facts.omitted) - omittedRoots;
    tally.add("omitted tones", weights.omittedTone * static_cast<double>(omittedTones));
    tally.add("omitted root", omittedRoots > 0 ? weights.omittedRoot : 0.0);
    tally.add("unplayed strings", weights.unplayedString * (shape.stringCount() - shape.soundingCount()));
    addMutedOuterStrings(tally, shape, facts, weights);
    tally.add("away from the nut", weights.nutDistanceFret * fretsAboveNut(shape));
    tally.add("style", againstStyle(shape, profile.preferences.style) ? weights.againstStyle : 0.0);
    tally.add("region", weights.outsideRegionFret * fretsOutside(shape, profile));
    tally.add("familiar", facts.familiarity == Familiarity::Familiar ? -weights.familiar : 0.0);
    tally.add("known", facts.familiarity == Familiarity::Known ? -weights.known : 0.0);
    return {.difficulty = difficulty, .score = tally.total};
}

} // namespace

bool isDyad(const theory::ChordTones& tones)
{
    return tones.allowed.size() <= kDyadTones;
}

ShapeScore scoreShape(const Shape& shape, const Fingering& fingering, const ShapeFacts& facts, const Profile& profile,
                      const RankingWeights& weights)
{
    return score(shape, fingering, facts, profile, weights, nullptr);
}

double shapeDifficulty(const Shape& shape, const Fingering& fingering, const RankingWeights& weights)
{
    Tally tally(nullptr);
    addDifficultyTerms(tally, shape, fingering, weights);
    return tally.total;
}

RankedShape rankShape(const Shape& shape, const Fingering& fingering, const ShapeFacts& facts, const Profile& profile,
                      const RankingWeights& weights)
{
    std::vector<ScoreTerm> breakdown;
    const auto [difficulty, scoreValue] = score(shape, fingering, facts, profile, weights, &breakdown);
    return RankedShape{.shape = shape,
                       .fingering = fingering,
                       .facts = facts,
                       .difficulty = difficulty,
                       .level = difficultyLevel(difficulty, weights),
                       .score = scoreValue,
                       .breakdown = std::move(breakdown)};
}

Difficulty difficultyLevel(const double difficulty, const RankingWeights& weights)
{
    if (difficulty <= weights.easy)
    {
        return Difficulty::Easy;
    }
    if (difficulty <= weights.medium)
    {
        return Difficulty::Medium;
    }
    if (difficulty <= weights.hard)
    {
        return Difficulty::Hard;
    }
    return Difficulty::VeryHard;
}

} // namespace guitarcomposer::guitar
