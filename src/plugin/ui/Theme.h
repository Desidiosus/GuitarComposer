// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/LookAndFeel.h"
#include "plugin/ui/Metrics.h"
#include "plugin/ui/Palette.h"
#include "plugin/ui/PixelGrid.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class TabStop : std::uint8_t
{
    Remove,
    Keep
};

const Palette& paletteOf(const juce::Component& component);
MenuLook menuLookOf(const juce::Component& component);
FieldLook fieldLookOf(const juce::Component& component);
float fontScaleOf(const juce::Component& component);

juce::Font textFont(const juce::Component& component);
juce::Font smallFont(const juce::Component& component);
juce::Font scaledFont(const juce::Component& component, float emPixels, FontWeight weight = FontWeight::Regular);
juce::Font boldFont(const juce::Component& component);
juce::Font titleFont(const juce::Component& component);
juce::Font chordNameFont(const juce::Component& component);
juce::Font numeralFont(const juce::Component& component);
juce::Font smallBoldFont(const juce::Component& component);
std::int32_t textWidth(const juce::Font& font, const juce::String& text);
juce::Path iconPath(const char* svgData, std::int32_t size);
const juce::Path& notAllowedIcon();
const juce::Path& exclamationMarkIcon();
const juce::Path& checkIcon();
const juce::Path& expandMoreIcon();
const juce::Path& playIcon();
const juce::Path& stopIcon();
const juce::Path& playOrStopIcon(bool playing);
const juce::Path& closeIcon();
const juce::Path& unfoldMoreIcon();
const juce::Path& recordIcon();
/// Fits the icon's whole SVG canvas, margin included, to the largest square centred in \p area.
juce::Colour enabledColour(juce::Colour colour, bool enabled);
void fillIcon(const juce::Graphics& g, const juce::Path& icon, juce::Rectangle<float> area);
float iconSideFor(const juce::Component& component, float iconSize);
/// Fills the largest square centred in \p area with rounded corners.
void fillSwatch(const juce::Graphics& g, juce::Rectangle<float> area);
juce::Path topRoundedEdge(juce::Rectangle<float> area);
void strokeDashed(const juce::Graphics& g, const juce::Path& path, float lineWidth);
void strokeInside(const juce::Graphics& g, juce::Rectangle<float> area, float cornerRadius, float lineWidth);
/// Paints inside \p area.
void paintSelectionRing(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, float cornerRadius,
                        const PixelGrid& pixels);
/// Needs Metrics::kFocusRingOutset of space around \p shape.
void drawFocusRingAround(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> shape, float cornerRadius);
void drawTabLabel(juce::Graphics& g, const juce::TabBarButton& button, juce::Rectangle<float> area, bool isMouseOver);
juce::Rectangle<std::int32_t> viewContent(const juce::Component& view);
juce::Component& popupHostOf(const juce::Component& component);
juce::PopupMenu themedMenu(const juce::Component& owner);
void showButtonMenu(juce::Button& button, juce::PopupMenu menu, std::function<void(std::int32_t)> onChoose = {});
juce::PopupMenu::Options dropdownListOptions(juce::Component& field, std::int32_t selectedItemId);
bool isDragAndDropActiveIn(juce::Component& component);
/// Clicks on \p component and its present children leave the keyboard focus where it is. TabStop::Remove also takes
/// them out of the Tab order.
void disableClickFocus(juce::Component& component, TabStop tabStop = TabStop::Remove);
void restoreFocus(juce::Component* component);
void centreTextVertically(juce::TextEditor& editor, juce::Justification justification);

void paintPopupBody(juce::Graphics& g, const Palette& palette, const juce::Path& body);
void paintPopupBody(juce::Graphics& g, const Palette& palette, const juce::Path& body, juce::Colour outline);
/// Draws the outline inside \p area.
void paintPopupBox(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area);
void paintPopupBox(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, juce::Colour outline);
void fillPanel(juce::Graphics& g, const juce::Component& component, juce::Rectangle<float> area);
void drawTitle(juce::Graphics& g, const juce::Component& component, const juce::String& title,
               juce::Rectangle<std::int32_t> area);
void setScrollAreaBounds(juce::Component& scrolled, juce::Viewport& viewport, juce::Rectangle<std::int32_t> content);
void setScrollAreaBounds(juce::Viewport& viewport, juce::Rectangle<std::int32_t> content);
/// Scrolls when \p position is within \p edgeSize of the viewport's edge, or outside the viewport.
void autoScrollParentViewport(const juce::Component& content, juce::Point<float> position, std::int32_t edgeSize);

std::int32_t scaledToFont(const juce::Component& component, std::int32_t pixels);
float scaledLength(const juce::Component& component, std::int32_t pixels);
PixelGrid pixelGridOf(const juce::Graphics& g, const juce::Component& component);
juce::Rectangle<float> snappedToPixels(const PixelGrid& pixels, juce::Rectangle<float> area);

} // namespace guitarcomposer::plugin
