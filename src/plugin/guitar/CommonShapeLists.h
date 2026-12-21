// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/CommonShapes.h"
#include "engine/guitar/instrument/Tuning.h"

namespace guitarcomposer::plugin
{

/// Message thread only.
bool hasCommonShapes(const guitar::Tuning& tuning);

/// Message thread only.
guitar::CommonShapeList commonShapesOrEmpty(const guitar::Tuning& tuning);

/// Message thread only.
void addGeneratedCommonShapes(guitar::CommonShapeList list);

} // namespace guitarcomposer::plugin
