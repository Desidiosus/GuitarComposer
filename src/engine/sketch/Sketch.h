// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace guitarcomposer::sketch
{

inline constexpr std::size_t kMaxSections = 64;

struct Sketch
{
    std::optional<theory::Scale> scale{};
    std::vector<Section> sections{Section{}};

    bool operator==(const Sketch&) const = default;
};

bool isFull(const Sketch& sketch);
std::optional<std::size_t> duplicateSection(Sketch& sketch, std::size_t index);

} // namespace guitarcomposer::sketch
