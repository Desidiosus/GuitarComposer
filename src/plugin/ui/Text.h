// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/text/Count.h"
#include "plugin/Utf8Text.h"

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

template <std::integral Count> juce::String countText(const Count count, const std::string_view noun)
{
    return textOf(text::countText(count, noun));
}

} // namespace guitarcomposer::plugin
