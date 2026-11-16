// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/sketch/ChordRowLayout.h"

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, RowDrop drop, const sketch::SketchChord& chord,
                       const analysis::Meter& songMeter);

} // namespace guitarcomposer::plugin
