// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Shape.h"

#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

struct Barre
{
    int firstString = 0;
    int lastString = 0;
    int finger = 1;

    bool operator==(const Barre&) const = default;
};

struct Fingering
{
    std::vector<int> fingers;
    std::vector<Barre> barres;

    [[nodiscard]] int fingerCount() const;
    [[nodiscard]] bool hasIndexBarre() const;

    bool operator==(const Fingering&) const = default;
};

std::optional<Fingering> fingerShape(const Shape& shape, int maxFingers);

} // namespace guitarcomposer::guitar
