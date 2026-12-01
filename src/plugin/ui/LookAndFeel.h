// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"
#include "plugin/ui/Palette.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class FontWeight : std::uint8_t
{
    Regular,
    Medium,
    Bold
};

struct Typefaces;

juce::Font fontOf(float emPixels, FontWeight weight);

class ThemedLookAndFeel final : public juce::LookAndFeel_V4
{
  public:
    ThemedLookAndFeel();

    void setLook(const WindowSettings& window);
    [[nodiscard]] float fontScale() const { return fontScale_; }
    [[nodiscard]] const Palette& palette() const { return *current_; }

    std::int32_t getSliderThumbRadius(juce::Slider& slider) override;
    void drawLinearSlider(juce::Graphics& g, std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height,
                          float sliderPos, float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;
    juce::Label* createSliderTextBox(juce::Slider& slider) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<std::int32_t>& area,
                                    const juce::String& name) override;
    juce::Font getTextButtonFont(juce::TextButton& button, std::int32_t buttonHeight) override;
    std::int32_t getTabButtonBestWidth(juce::TabBarButton& button, std::int32_t tabDepth) override;
    void drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown) override;
    void drawTabbedButtonBarBackground(juce::TabbedButtonBar&, juce::Graphics&) override {}
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, std::int32_t, std::int32_t) override {}
    std::int32_t getCallOutBoxBorderSize(const juce::CallOutBox&) override;
    void drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path,
                                  juce::Image& cachedImage) override;

  private:
    void setTheme(ColourTheme theme);
    [[nodiscard]] juce::Font controlFont(FontWeight weight = FontWeight::Regular) const;

    juce::SharedResourcePointer<Typefaces> loadedTypefaces_;

    const Palette* current_ = nullptr;
    float fontScale_ = 1.0f;
};

} // namespace guitarcomposer::plugin
