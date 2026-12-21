// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ButtonState.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

/// Sizes at 100 % font size. The icon keeps its share of the button when the button grows with the font.
struct IconButtonStyle
{
    float iconSize = Metrics::kIconSize;
    float buttonSize = Metrics::kControlHeight;
};

inline constexpr IconButtonStyle kIconButtonStyle{};

inline constexpr IconButtonStyle kSmallIconButtonStyle{.buttonSize = Metrics::kSmallButtonSize};

inline constexpr IconButtonStyle kPlayButtonStyle{.iconSize = Metrics::kLargeIconSize};

inline constexpr IconButtonStyle kLargeIconSmallButtonStyle{.iconSize = Metrics::kLargeIconSize,
                                                            .buttonSize = Metrics::kSmallButtonSize};

void drawButtonTile(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, const ButtonState& state);

/// \p component is the one \p g paints into, and \p area the button's place in it.
void paintIconButton(juce::Graphics& g, const juce::Component& component, juce::Rectangle<float> area,
                     const juce::Path& icon, const IconButtonStyle& style, const ButtonState& state);

/// The toggle state marks an open popup. A toggle displays its state with an icon.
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

void setPlayOrStop(IconButton& button, bool playing);

} // namespace guitarcomposer::plugin
