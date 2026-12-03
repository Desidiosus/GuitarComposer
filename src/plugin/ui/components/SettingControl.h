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
    /// The bounds to give a control whose shape should fill \p shape. A control that draws outside its shape asks
    /// for more.
    [[nodiscard]] virtual juce::Rectangle<std::int32_t> boundsAround(const juce::Rectangle<std::int32_t> shape) const
    {
        return shape;
    }
};

} // namespace guitarcomposer::plugin
