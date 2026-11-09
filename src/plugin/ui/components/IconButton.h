// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct IconButtonStyle
{
    float cornerRadius = 0.0f;
    float iconScale = 1.0f;
    bool showsPressed = false;
};

class IconButton final : public juce::Button
{
  public:
    IconButton(const juce::String& name, juce::Path icon, const IconButtonStyle& style);

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    [[nodiscard]] juce::Rectangle<float> iconArea(juce::Rectangle<float> area) const;

    juce::Path icon_;
    IconButtonStyle style_;
};

} // namespace guitarcomposer::plugin
