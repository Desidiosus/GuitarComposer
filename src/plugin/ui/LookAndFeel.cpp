// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/LookAndFeel.h"

#include "BinaryData.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/MenuLook.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/NumberWell.h"
#include "plugin/ui/components/WordButton.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

juce::LookAndFeel_V4::ColourScheme schemeFor(const Palette& palette)
{
    return {palette.rosewood, palette.panel,      palette.panel,    palette.outline, palette.bone,
            palette.choiceOn, palette.onChoiceOn, palette.choiceOn, palette.bone};
}

constexpr float kCallOutBodyOutset = 4.5f;
constexpr std::size_t kFontWeightCount = std::to_underlying(FontWeight::Bold) + 1;

juce::Typeface::Ptr typefaceFrom(const char* data, const std::int32_t size)
{
    return juce::Typeface::createSystemTypefaceFor(data, static_cast<std::size_t>(size));
}

// Lists of values open with their value highlighted. A dropdown is one even before it has a value.
bool isValueList(const juce::PopupMenu::Options& options)
{
    return options.getInitiallySelectedItemId() != 0 ||
           dynamic_cast<juce::ComboBox*>(options.getTopLevelTargetComponent()) != nullptr;
}

class DropdownValue final : public juce::Label
{
  public:
    void paint(juce::Graphics& g) override { fieldLookOf(*this).paintValue(g, *this, getLocalBounds().toFloat()); }
};

} // namespace

struct Typefaces
{
    Typefaces();

    std::array<juce::Typeface::Ptr, kFontWeightCount> faces;
};

Typefaces::Typefaces()
    : faces{typefaceFrom(BinaryData::MPLUS1pRegular_ttf, BinaryData::MPLUS1pRegular_ttfSize),
            typefaceFrom(BinaryData::MPLUS1pMedium_ttf, BinaryData::MPLUS1pMedium_ttfSize),
            typefaceFrom(BinaryData::MPLUS1pBold_ttf, BinaryData::MPLUS1pBold_ttfSize)}
{
}

juce::Font fontOf(const float emPixels, const FontWeight weight)
{
    const juce::SharedResourcePointer<Typefaces> typefaces;
    return juce::FontOptions(typefaces->faces.at(std::to_underlying(weight))).withPointHeight(emPixels);
}

ThemedLookAndFeel::ThemedLookAndFeel()
{
    setTheme(ColourTheme::Dark);
}

void ThemedLookAndFeel::setLook(const WindowSettings& window)
{
    setTheme(window.theme);
    fontScale_ = static_cast<float>(window.fontPercent) / kWholePercent;
}

void ThemedLookAndFeel::setTheme(const ColourTheme theme)
{
    current_ = &paletteFor(theme);
    setColourScheme(schemeFor(*current_));
    setColour(juce::TextEditor::highlightColourId, current_->choiceOn);
    setColour(juce::TextEditor::highlightedTextColourId, current_->onChoiceOn);
    setColour(juce::ScrollBar::thumbColourId, current_->focus);
}

std::int32_t ThemedLookAndFeel::getSliderThumbRadius(juce::Slider& slider)
{
    return slider.isTwoValue() ? Metrics::kRangeThumbRadius : LookAndFeel_V4::getSliderThumbRadius(slider);
}

void ThemedLookAndFeel::drawLinearSlider(juce::Graphics& g, const std::int32_t x, const std::int32_t y,
                                         const std::int32_t width, const std::int32_t height, const float sliderPos,
                                         const float minSliderPos, const float maxSliderPos,
                                         const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (!slider.isTwoValue())
    {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }
    const auto track = juce::Rectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width),
                                       static_cast<float>(height))
                           .withSizeKeepingCentre(static_cast<float>(width), Metrics::kRangeTrackHeight);
    g.setColour(current_->control);
    g.fillRoundedRectangle(track, Metrics::kRangeTrackHeight / 2);
    g.setColour(current_->choiceOn);
    g.fillRect(track.withLeft(minSliderPos).withRight(maxSliderPos));
    for (const float position : {minSliderPos, maxSliderPos})
    {
        const auto thumb = juce::Rectangle(2.0f * Metrics::kRangeThumbRadius, 2.0f * Metrics::kRangeThumbRadius)
                               .withCentre({position, track.getCentreY()});
        g.setColour(current_->bone);
        g.fillEllipse(thumb);
        g.setColour(slider.hasKeyboardFocus(false) ? current_->focus : current_->outline);
        g.drawEllipse(thumb.reduced(0.5f), 1.0f);
    }
}

juce::Font ThemedLookAndFeel::controlFont(const FontWeight weight) const
{
    return fontOf(Metrics::kFontSize * fontScale_, weight);
}

juce::Label* ThemedLookAndFeel::createSliderTextBox(juce::Slider&)
{
    auto* box = new NumberWell();
    box->setFont(controlFont());
    return box;
}

juce::Font ThemedLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return controlFont();
}

FieldLook ThemedLookAndFeel::fieldLook() const
{
    return {*current_, fontScale_};
}

void ThemedLookAndFeel::drawComboBox(juce::Graphics& g, const std::int32_t width, const std::int32_t height, bool,
                                     std::int32_t, std::int32_t, std::int32_t, std::int32_t, juce::ComboBox& box)
{
    fieldLook().paintDropdown(g, juce::Rectangle(width, height).toFloat(), box);
}

juce::Label* ThemedLookAndFeel::createComboBoxTextBox(juce::ComboBox&)
{
    return new DropdownValue();
}

void ThemedLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(fieldLook().dropdownValueArea(box.getLocalBounds().toFloat()).toNearestInt());
    label.setFont(getComboBoxFont(box));
}

void ThemedLookAndFeel::fillTextEditorBackground(juce::Graphics& g, const std::int32_t width, const std::int32_t height,
                                                 juce::TextEditor&)
{
    fieldLook().paintWell(g, juce::Rectangle(width, height).toFloat());
}

void ThemedLookAndFeel::drawTextEditorOutline(juce::Graphics& g, const std::int32_t width, const std::int32_t height,
                                              juce::TextEditor& editor)
{
    fieldLook().paintEdge(g, juce::Rectangle(width, height).toFloat(), fieldEdgeOf(editor));
}

std::int32_t ThemedLookAndFeel::getCallOutBoxBorderSize(const juce::CallOutBox&)
{
    return static_cast<std::int32_t>(std::ceil(popupShadowReach() - kCallOutBodyOutset));
}

void ThemedLookAndFeel::drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path,
                                                 juce::Image&)
{
    paintPopupShadow(g, *current_,
                     box.getLocalBounds().reduced(box.getBorderSize()).toFloat().expanded(kCallOutBodyOutset));
    paintPopupBody(g, *current_, path);
}

MenuLook ThemedLookAndFeel::menuLook() const
{
    return {*current_, fontScale_};
}

std::int32_t ThemedLookAndFeel::getPopupMenuBorderSizeWithOptions(const juce::PopupMenu::Options&)
{
    return Metrics::kMenuInset;
}

void ThemedLookAndFeel::drawPopupMenuBackgroundWithOptions(juce::Graphics& g, const std::int32_t width,
                                                           const std::int32_t height, const juce::PopupMenu::Options&)
{
    menuLook().paintBody(g, {width, height});
}

void ThemedLookAndFeel::getIdealPopupMenuItemSizeWithOptions(const juce::String& text, const bool isSeparator,
                                                             std::int32_t, std::int32_t& idealWidth,
                                                             std::int32_t& idealHeight,
                                                             const juce::PopupMenu::Options& options)
{
    const auto look = menuLook();
    idealWidth = look.rowWidth({.text = text, .hasTickColumn = isValueList(options)});
    idealHeight = isSeparator ? MenuLook::separatorHeight() : look.rowHeight();
}

void ThemedLookAndFeel::drawPopupMenuItemWithOptions(juce::Graphics& g, const juce::Rectangle<std::int32_t>& area,
                                                     const bool isHighlighted, const juce::PopupMenu::Item& item,
                                                     const juce::PopupMenu::Options& options)
{
    const auto tile = area.reduced(Metrics::kMenuInset, 0);
    if (item.isSeparator)
    {
        menuLook().paintSeparator(g, tile);
        return;
    }
    menuLook().paintRow(g, tile,
                        {.text = item.text,
                         .hasTickColumn = isValueList(options),
                         .ticked = item.isTicked,
                         .enabled = item.isEnabled,
                         .highlighted = isHighlighted,
                         .hasSubMenu = item.subMenu != nullptr && item.subMenu->getNumItems() > 0});
}

void ThemedLookAndFeel::getIdealPopupMenuSectionHeaderSizeWithOptions(const juce::String& text, std::int32_t,
                                                                      std::int32_t& idealWidth,
                                                                      std::int32_t& idealHeight,
                                                                      const juce::PopupMenu::Options&)
{
    const auto look = menuLook();
    idealWidth = look.headingWidth(text);
    idealHeight = look.rowHeight();
}

void ThemedLookAndFeel::drawPopupMenuSectionHeaderWithOptions(juce::Graphics& g,
                                                              const juce::Rectangle<std::int32_t>& area,
                                                              const juce::String& sectionName,
                                                              const juce::PopupMenu::Options&)
{
    menuLook().paintHeading(g, area, sectionName);
}

void ThemedLookAndFeel::drawPopupMenuUpDownArrowWithOptions(juce::Graphics& g, const std::int32_t width,
                                                            const std::int32_t height, const bool isScrollUpArrow,
                                                            const juce::PopupMenu::Options&)
{
    menuLook().paintScrollStrip(g, {width, height}, isScrollUpArrow);
}

void ThemedLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                             const bool isMouseOver, const bool isButtonDown)
{
    paintWordButton(g, button, WordButtonStyle::Raised, button.getButtonText(), {},
                    wordButtonStateOf(button, isMouseOver, isButtonDown));
}

std::int32_t ThemedLookAndFeel::getTabButtonBestWidth(juce::TabBarButton& button, std::int32_t)
{
    return textWidth(controlFont(), button.getButtonText()) + 2 * widthForFont(button, Metrics::kTabPadding);
}

void ThemedLookAndFeel::drawTabButton(juce::TabBarButton& button, juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto area = button.getLocalBounds().toFloat();
    drawTabLabel(g, button, area, isMouseOver);
    if (button.isFrontTab())
    {
        g.setColour(current_->amber);
        g.fillRect(area.withTop(area.getBottom() - Metrics::kTabUnderlineHeight));
    }
}

std::int32_t ThemedLookAndFeel::getDefaultScrollbarWidth()
{
    return juce::roundToInt(static_cast<float>(Metrics::kScrollBarThickness) * fontScale_);
}

void ThemedLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar& bar, const std::int32_t x,
                                      const std::int32_t y, const std::int32_t width, const std::int32_t height,
                                      const bool isVertical, const std::int32_t thumbStart,
                                      const std::int32_t thumbSize, const bool isMouseOver, const bool isMouseDown)
{
    const auto thickness = widthForFont(bar, Metrics::kScrollThumbThickness);
    const auto band = isVertical ? width : height;
    const auto across = (band - thickness) / 2;
    const auto thumb = isVertical ? juce::Rectangle(x + across, thumbStart, thickness, thumbSize)
                                  : juce::Rectangle(thumbStart, y + across, thumbSize, thickness);
    const auto snapped = onPixels(pixelGridOf(g, bar), thumb.toFloat());
    const auto rest = bar.findColour(juce::ScrollBar::thumbColourId);
    g.setColour(isMouseOver || isMouseDown ? rest.interpolatedWith(current_->bone, 0.5f) : rest);
    g.fillRoundedRectangle(snapped, std::min(snapped.getWidth(), snapped.getHeight()) / 2.0f);
}

} // namespace guitarcomposer::plugin
