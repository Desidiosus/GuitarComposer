// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/pitch/PitchClassSet.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

enum class ScaleFit : std::uint8_t
{
    Inside,
    OneNoteOutside,
    Outside
};

ScaleFit scaleFitOf(theory::PitchClassSet notes, const theory::Scale& scale);

} // namespace guitarcomposer::plugin
