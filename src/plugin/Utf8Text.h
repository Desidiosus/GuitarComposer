// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>
#include <string_view>

namespace guitarcomposer::plugin
{

inline juce::String textOf(const std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

} // namespace guitarcomposer::plugin
