// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/pitch/Interval.h"

#include <cstdint>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::int32_t kDyadTones = 2;

struct RankingWeights
{
    double spanFret = 0.75;
    double finger = 0.5;
    double indexBarre = 1.25;
    double sharedFinger = 1.0;
    double innerMutedString = 1.5;
    double positionFret = 0.1;

    double rootNotInBass = 4.0;
    double omittedTone = 1.0;
    double omittedRoot = 3.0;
    double unplayedString = 0.4;
    double mutedTopString = 1.0;
    double dyadHighBassString = 1.0;
    double nutDistanceFret = 0.1;
    double fretOutsideRange = 0.5;
    double familiar = 2.0;
    double known = 4.0;
    double capoFret = 0.5;

    double easyMaxDifficulty = 3.0;
    double mediumMaxDifficulty = 6.0;
    double hardMaxDifficulty = 9.0;
};

struct ScoreTerm
{
    std::string_view name;
    double cost = 0.0;
};

struct ShapeTraits
{
    bool rootInBass = true;
    bool dyad = false;
    std::vector<theory::Interval> omitted;
    Familiarity familiarity = Familiarity::None;
};

struct RankedShape
{
    Shape shape;
    Fingering fingering;
    ShapeTraits traits;
    double difficulty = 0.0;
    Difficulty level = Difficulty::Easy;
    double score = 0.0;
    std::vector<ScoreTerm> breakdown;
};

struct ShapeScore
{
    double difficulty = 0.0;
    double score = 0.0;
};

bool isDyad(const theory::ChordTones& tones);
ShapeScore scoreShape(const Shape& shape, const Fingering& fingering, const ShapeTraits& traits, const Profile& profile,
                      const RankingWeights& weights);
double shapeDifficulty(const Shape& shape, const Fingering& fingering, const RankingWeights& weights);
RankedShape rankShape(const Shape& shape, const Fingering& fingering, const ShapeTraits& traits, const Profile& profile,
                      const RankingWeights& weights);
Difficulty difficultyLevel(double difficulty, const RankingWeights& weights);

} // namespace guitarcomposer::guitar
