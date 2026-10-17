// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/LoadError.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/guitar/TuningCatalogue.h"
#include "engine/theory/Catalogue.h"

#include <expected>

namespace guitarcomposer::plugin
{

struct EmbeddedData
{
    theory::Catalogue catalogue;
    guitar::TuningCatalogue tunings;
    guitar::ShapeLibrary shapes;
};

using LoadedData = std::expected<EmbeddedData, data::LoadError>;

// The data compiled into the plugin, loaded on first use.
const LoadedData& embeddedData();

inline const theory::Catalogue* embeddedCatalogue()
{
    const auto& loaded = embeddedData();
    return loaded ? &loaded->catalogue : nullptr;
}

inline const guitar::TuningCatalogue* embeddedTunings()
{
    const auto& loaded = embeddedData();
    return loaded ? &loaded->tunings : nullptr;
}

} // namespace guitarcomposer::plugin
