// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Scale.h"

#include <optional>

namespace guitarcomposer::theory
{

struct SpellingContext
{
    std::optional<Scale> key;
};

Note tonicSpelling(int pitchClass, const ScaleType& type);
Note spell(int pitchClass, const SpellingContext& context,
           SpellingPolicy policy = SpellingPolicy::ScaleAware);

} // namespace guitarcomposer::theory
