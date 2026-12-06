// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class TuningAndCapo final : public juce::Component
{
  public:
    /// Shows \p tuning over \p capo while it lives. \p owner keeps them and gives the font size.
    TuningAndCapo(Component& tuning, Component& capo, const Component& owner);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    [[nodiscard]] juce::Rectangle<std::int32_t> rowArea(std::int32_t row) const;

    Component& tuning_;
    Component& capo_;
    std::int32_t fieldLeft_;
    std::int32_t rowHeight_;
};

} // namespace guitarcomposer::plugin
