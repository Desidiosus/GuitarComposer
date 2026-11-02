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
    juce::Colour focus;
    juce::Colour selection;
    juce::Colour onSelection;
    juce::Colour control;
    juce::Colour controlHover;
    juce::Colour dim;
    juce::Colour scaleNote;
    juce::Colour scaleRoot;
};

struct Metrics
{
    static constexpr float kFontHeight = 14.0f;
    static constexpr float kSmallFontHeight = 11.0f;
    static constexpr float kStatusFontHeight = 13.0f;
    static constexpr float kTitleFontHeight = 16.0f;
    static constexpr int kTopBarHeight = 38;
    static constexpr int kStatusBarHeight = 24;
    static constexpr int kGutter = 10;
    static constexpr int kGap = 6;
    static constexpr int kTextInset = 12;
    static constexpr float kCornerRadius = 6.0f;
    static constexpr float kTabUnderlineHeight = 2.0f;
    static constexpr int kControlHeight = 26;
    static constexpr int kTwoLineControlHeight = 44;
    static constexpr int kTwoLineInset = 3;
    static constexpr int kExamplesGap = 4;
    static constexpr int kSmallButtonSize = 24;
    static constexpr int kWideMenuWidth = 150;
    static constexpr int kFretSliderWidth = 216;
    static constexpr int kRangeThumbRadius = 7;
    static constexpr float kRangeTrackHeight = 4.0f;
    static constexpr int kFretFieldWidth = 36;
    static constexpr int kSegmentPadding = 14;
    static constexpr int kChipPadding = 10;
    static constexpr int kChipGap = 8;
    static constexpr int kSwitchWidth = 34;
    static constexpr int kSwitchHeight = 18;
    static constexpr int kStepperValueWidth = 36;
    static constexpr int kLabelColumnWidth = 200;
    static constexpr int kRowPadding = 5;
    static constexpr int kHeadingHeight = 24;
    static constexpr int kDialogWidth = 640;
    static constexpr int kDialogHeaderHeight = 40;
    static constexpr int kDialogTabBarHeight = 32;
    static constexpr int kDialogPadding = 16;
};

class ThemedLookAndFeel final : public juce::LookAndFeel_V4
{
  public:
    ThemedLookAndFeel();

    void setLook(const WindowSettings& window);
    [[nodiscard]] float fontScale() const { return fontScale_; }
    [[nodiscard]] const Palette& palette() const { return *current_; }

    int getSliderThumbRadius(juce::Slider& slider) override;
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                          float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;
    juce::Label* createSliderTextBox(juce::Slider& slider) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
    int getTabButtonBestWidth(juce::TabBarButton& button, int tabDepth) override;
    void drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver,
                       bool isMouseDown) override;
    void drawTabbedButtonBarBackground(juce::TabbedButtonBar&, juce::Graphics&) override {}
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, int, int) override {}

  private:
    void setTheme(ColourTheme theme);
    [[nodiscard]] juce::Font scaled(const juce::Font& font) const;

    const Palette* current_ = nullptr;
    float fontScale_ = 1.0f;
};

const Palette& paletteOf(const juce::Component& component);

juce::Font textFont(const juce::Component& component);
juce::Font smallFont(const juce::Component& component);
juce::Font fontOfHeight(const juce::Component& component, float height);
int textWidth(const juce::Font& font, const juce::String& text);

int widthForFont(const juce::Component& component, int width);

} // namespace guitarcomposer::plugin
