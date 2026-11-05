// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SettingControl : public juce::Component
{
  public:
    [[nodiscard]] virtual juce::Point<std::int32_t> preferredSize() const = 0;
};

} // namespace guitarcomposer::plugin
