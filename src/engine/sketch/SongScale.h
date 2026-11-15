// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"

#include <optional>
#include <span>

namespace guitarcomposer::sketch
{

/// Empty \p sections means every section.
theory::ScaleMaterial materialOf(const Sketch& sketch, std::span<const SectionId> sections,
                                 const theory::Catalogue& catalogue);

std::optional<theory::Scale> detectedScale(const theory::ScaleMaterial& material, const theory::Catalogue& catalogue);

std::optional<theory::Scale> songScale(const Sketch& sketch, const theory::Catalogue& catalogue);

} // namespace guitarcomposer::sketch
