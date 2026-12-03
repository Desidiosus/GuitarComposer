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
class MenuLook;
class FieldLook;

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
    void drawComboBox(juce::Graphics& g, std::int32_t width, std::int32_t height, bool isButtonDown,
                      std::int32_t buttonX, std::int32_t buttonY, std::int32_t buttonWidth, std::int32_t buttonHeight,
                      juce::ComboBox& box) override;
    juce::Label* createComboBoxTextBox(juce::ComboBox& box) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
    void fillTextEditorBackground(juce::Graphics& g, std::int32_t width, std::int32_t height,
                                  juce::TextEditor& editor) override;
    void drawTextEditorOutline(juce::Graphics& g, std::int32_t width, std::int32_t height,
                               juce::TextEditor& editor) override;
    std::int32_t getPopupMenuBorderSizeWithOptions(const juce::PopupMenu::Options& options) override;
    void drawPopupMenuBackgroundWithOptions(juce::Graphics& g, std::int32_t width, std::int32_t height,
                                            const juce::PopupMenu::Options& options) override;
    void getIdealPopupMenuItemSizeWithOptions(const juce::String& text, bool isSeparator,
                                              std::int32_t standardMenuItemHeight, std::int32_t& idealWidth,
                                              std::int32_t& idealHeight,
                                              const juce::PopupMenu::Options& options) override;
    void drawPopupMenuItemWithOptions(juce::Graphics& g, const juce::Rectangle<std::int32_t>& area, bool isHighlighted,
                                      const juce::PopupMenu::Item& item,
                                      const juce::PopupMenu::Options& options) override;
    void getIdealPopupMenuSectionHeaderSizeWithOptions(const juce::String& text, std::int32_t standardMenuItemHeight,
                                                       std::int32_t& idealWidth, std::int32_t& idealHeight,
                                                       const juce::PopupMenu::Options& options) override;
    void drawPopupMenuSectionHeaderWithOptions(juce::Graphics& g, const juce::Rectangle<std::int32_t>& area,
                                               const juce::String& sectionName,
                                               const juce::PopupMenu::Options& options) override;
    void drawPopupMenuUpDownArrowWithOptions(juce::Graphics& g, std::int32_t width, std::int32_t height,
                                             bool isScrollUpArrow, const juce::PopupMenu::Options& options) override;
    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                              bool isMouseOver, bool isButtonDown) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override {}
    std::int32_t getTabButtonBestWidth(juce::TabBarButton& button, std::int32_t tabDepth) override;
    void drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown) override;
    void drawTabbedButtonBarBackground(juce::TabbedButtonBar&, juce::Graphics&) override {}
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, std::int32_t, std::int32_t) override {}
    std::int32_t getCallOutBoxBorderSize(const juce::CallOutBox&) override;
    void drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path,
                                  juce::Image& cachedImage) override;
    std::int32_t getDefaultScrollbarWidth() override;
    void drawScrollbar(juce::Graphics& g, juce::ScrollBar& bar, std::int32_t x, std::int32_t y, std::int32_t width,
                       std::int32_t height, bool isVertical, std::int32_t thumbStart, std::int32_t thumbSize,
                       bool isMouseOver, bool isMouseDown) override;

  private:
    void setTheme(ColourTheme theme);
    [[nodiscard]] juce::Font controlFont(FontWeight weight = FontWeight::Regular) const;
    [[nodiscard]] MenuLook menuLook() const;
    [[nodiscard]] FieldLook fieldLook() const;

    juce::SharedResourcePointer<Typefaces> loadedTypefaces_;

    const Palette* current_ = nullptr;
    float fontScale_ = 1.0f;
};

} // namespace guitarcomposer::plugin
