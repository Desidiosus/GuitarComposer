// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/CommonShapes.h"
#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/Catalogue.h"

namespace guitarcomposer::plugin
{

struct EmbeddedData
{
    theory::Catalogue catalogue;
    guitar::TuningCatalogue tunings;
    guitar::ShapeLibrary shapes;
    guitar::CommonShapes commonShapes;
};

/// The data compiled into the plugin, loaded on first use. The tests load the same files, so a load
/// failure means a broken build and throws.
const EmbeddedData& embeddedData();

inline const theory::Catalogue& embeddedCatalogue()
{
    return embeddedData().catalogue;
}

inline const guitar::TuningCatalogue& embeddedTunings()
{
    return embeddedData().tunings;
}

} // namespace guitarcomposer::plugin
