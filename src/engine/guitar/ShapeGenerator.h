// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/Ranking.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::size_t kDefaultShapeLimit = 200;

struct ShapeSources
{
    const theory::Catalogue* catalogue = nullptr;
    const ShapeLibrary* library = nullptr;
    const KnownShapes* known = nullptr;
    RankingWeights weights;
    std::size_t limit = kDefaultShapeLimit;
};

struct Setup
{
    Profile profile;
    KnownShapes known;
    const ShapeLibrary* library = nullptr;

    [[nodiscard]] ShapeSources sources(const theory::Catalogue& catalogue, std::size_t limit) const;

    bool operator==(const Setup&) const = default;
};

std::vector<RankedShape> generateShapes(const theory::Chord& chord, const Profile& profile,
                                        const ShapeSources& sources);
std::optional<RankedShape> bestShape(const theory::Chord& chord, const Profile& profile,
                                     const ShapeSources& sources);

} // namespace guitarcomposer::guitar
