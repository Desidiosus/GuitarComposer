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

/// Throws when the data fails to load. The tests load the same files, so that only happens in a broken build.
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
