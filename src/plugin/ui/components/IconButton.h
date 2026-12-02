// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct IconButtonStyle
{
    float iconScale = 1.0f;
};

inline constexpr IconButtonStyle kBarButtonStyle{.iconScale = 0.95f};

inline constexpr IconButtonStyle kToolbarButtonStyle{.iconScale = 0.75f};

struct IconButtonState
{
    bool enabled = true;
    bool highlighted = false;
    bool pressed = false;
    bool on = false;
};

void paintIconButton(juce::Graphics& g, const juce::Component& button, const juce::Path& icon,
                     const IconButtonStyle& style, const IconButtonState& state);

class IconButton final : public juce::Button
{
  public:
    IconButton(const juce::String& name, juce::Path icon, const IconButtonStyle& style);

    void setIcon(juce::Path icon);

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    juce::Path icon_;
    IconButtonStyle style_;
};

} // namespace guitarcomposer::plugin
