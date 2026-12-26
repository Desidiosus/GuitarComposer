// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/Ranking.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/Chord.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

class CommonShapes;

inline constexpr std::size_t kDefaultShapeLimit = 200;

struct ShapeSources
{
    const theory::Catalogue* catalogue = nullptr;
    const ShapeLibrary* library = nullptr;
    const KnownShapes* known = nullptr;
    RankingWeights weights;
    std::size_t limit = kDefaultShapeLimit;
};

struct VoicingSetup
{
    Profile profile;
    KnownShapes known;
    const ShapeLibrary* library = nullptr;
    const CommonShapes* commonShapes = nullptr;

    [[nodiscard]] ShapeSources sources(const theory::Catalogue& catalogue, std::size_t limit) const;

    bool operator==(const VoicingSetup&) const = default;
};

std::vector<RankedShape> generateShapes(const theory::Chord& chord, const Profile& profile,
                                        const ShapeSources& sources);
std::optional<RankedShape> bestShape(const theory::Chord& chord, const Profile& profile, const ShapeSources& sources);

} // namespace guitarcomposer::guitar
