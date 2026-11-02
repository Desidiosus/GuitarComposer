// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/UserSettings.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct Palette
{
    juce::Colour background;
    juce::Colour panel;
    juce::Colour raised;
    juce::Colour outline;
    juce::Colour text;
    juce::Colour dimText;
    juce::Colour accent;
    juce::Colour selection;
    juce::Colour onSelection;
    juce::Colour control;
    juce::Colour controlHover;
    juce::Colour scaleNote;
    juce::Colour scaleRoot;
};

struct Metrics
{
    static constexpr float kFontHeight = 14.0f;
    static constexpr float kStatusFontHeight = 13.0f;
    static constexpr int kTopBarHeight = 38;
    static constexpr int kStatusBarHeight = 24;
    static constexpr int kGutter = 10;
    static constexpr int kGap = 6;
    static constexpr int kTextInset = 12;
    static constexpr float kCornerRadius = 6.0f;
};

inline juce::Font textFont()
{
    return juce::FontOptions(Metrics::kFontHeight);
}

class ThemedLookAndFeel final : public juce::LookAndFeel_V4
{
  public:
    ThemedLookAndFeel();

    void setTheme(ColourTheme theme);
    [[nodiscard]] const Palette& palette() const { return *current_; }

    void drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver,
                       bool isMouseDown) override;
    void drawTabbedButtonBarBackground(juce::TabbedButtonBar&, juce::Graphics&) override {}
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, int, int) override {}

  private:
    const Palette* current_ = nullptr;
};

const Palette& paletteOf(const juce::Component& component);

} // namespace guitarcomposer::plugin
