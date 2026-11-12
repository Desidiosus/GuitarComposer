// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"

namespace guitarcomposer::plugin
{

/// Keeps \p open while it exists, otherwise opens the first section.
sketch::SectionId stillOpen(const sketch::Sketch& sketch, sketch::SectionId open);

} // namespace guitarcomposer::plugin
