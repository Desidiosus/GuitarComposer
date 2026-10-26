// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/theory/Scale.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace guitarcomposer::sketch
{

struct Sketch
{
    theory::Scale scale;
    std::vector<Section> sections{};

    bool operator==(const Sketch&) const = default;
};

std::optional<std::size_t> duplicateSection(Sketch& sketch, std::size_t index);

} // namespace guitarcomposer::sketch
