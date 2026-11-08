// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Shape.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

struct Barre
{
    std::int32_t firstString = 0;
    std::int32_t lastString = 0;
    std::int32_t finger = 1;

    bool operator==(const Barre&) const = default;
};

struct Fingering
{
    std::vector<std::int32_t> fingers;
    std::vector<Barre> barres;

    [[nodiscard]] std::int32_t fingerCount() const;
    [[nodiscard]] bool hasIndexBarre() const;

    bool operator==(const Fingering&) const = default;
};

std::optional<Fingering> fingerShape(const Shape& shape, std::int32_t maxFingers);
std::optional<Fingering> storedOrFingered(const Shape& shape, const Fingering* stored, std::int32_t maxFingers);

} // namespace guitarcomposer::guitar
