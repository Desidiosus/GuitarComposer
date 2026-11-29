// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class BottomPanel final : public juce::Component
{
  public:
    explicit BottomPanel(juce::Component& scales);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    [[nodiscard]] juce::Rectangle<std::int32_t> titleArea() const;

    juce::Component& scales_;
};

} // namespace guitarcomposer::plugin
