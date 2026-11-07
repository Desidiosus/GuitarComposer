// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <concepts>
#include <juce_core/juce_core.h>

namespace guitarcomposer::plugin
{

template <std::integral Count> juce::String countText(const Count count, const juce::String& noun)
{
    return juce::String(count) + " " + noun + (count == 1 ? "" : "s");
}

} // namespace guitarcomposer::plugin
