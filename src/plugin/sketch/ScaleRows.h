// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"

#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct ScaleRow
{
    theory::Scale scale;
    std::string name;
    std::string notesFit;
    std::string chordsFit;
    std::string mode;
    double brightness = 0.0;
};

/// The rows come in theory::findScales() order for \p material.
std::vector<ScaleRow> scaleRows(const theory::ScaleMaterial& material, const theory::ScaleFilters& filters,
                                const theory::Catalogue& catalogue);

} // namespace guitarcomposer::plugin
