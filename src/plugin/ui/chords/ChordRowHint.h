// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Text.h"

#include <cstddef>
#include <juce_core/juce_core.h>

namespace guitarcomposer::plugin
{

inline constexpr auto kHintLabel = "Chords";

inline juce::String chordsLabel(const std::size_t count)
{
    return count > 1 ? countText(count, "chord") : juce::String(kHintLabel);
}

inline juce::String selectedCountLabel(const std::size_t count)
{
    return juce::String(count) + " selected";
}

} // namespace guitarcomposer::plugin
