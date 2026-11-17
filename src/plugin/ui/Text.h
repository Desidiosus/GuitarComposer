// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <concepts>
#include <juce_core/juce_core.h>
#include <string_view>

namespace guitarcomposer::plugin
{

#if JUCE_MAC
inline constexpr std::string_view kCommandClick = "Cmd+click";
#else
inline constexpr std::string_view kCommandClick = "Ctrl+click";
#endif

inline juce::String textOf(const std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

template <std::integral Count> juce::String countText(const Count count, const juce::String& noun)
{
    return juce::String(count) + " " + noun + (count == 1 ? "" : "s");
}

} // namespace guitarcomposer::plugin
