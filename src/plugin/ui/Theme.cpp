// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Theme.h"

#include "BinaryData.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/MenuLook.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <juce_audio_processors/juce_audio_processors.h>

namespace guitarcomposer::plugin
{

namespace
{

const ThemedLookAndFeel* themedOf(const juce::Component& component)
{
    return dynamic_cast<const ThemedLookAndFeel*>(&component.getLookAndFeel());
}

} // namespace

float fontScaleOf(const juce::Component& component)
{
    const auto* themed = themedOf(component);
    return themed != nullptr ? themed->fontScale() : 1.0f;
}

const Palette& paletteOf(const juce::Component& component)
{
    if (const auto* themed = themedOf(component))
    {
        return themed->palette();
    }
    return paletteFor(ColourTheme::Dark);
}

MenuLook menuLookOf(const juce::Component& component)
{
    return {paletteOf(component), fontScaleOf(component)};
}

FieldLook fieldLookOf(const juce::Component& component)
{
    return {paletteOf(component), fontScaleOf(component)};
}

std::int32_t textWidth(const juce::Font& font, const juce::String& text)
{
    return juce::GlyphArrangement::getStringWidthInt(font, text);
}

juce::Path iconPath(const char* svgData, const std::int32_t size)
{
    const auto drawable = juce::Drawable::createFromImageData(svgData, static_cast<std::size_t>(size));
    const auto canvas = drawable->getContentBounds();
    auto path = drawable->getOutlineAsPath();
    path.applyTransform(juce::AffineTransform::translation(-canvas.getX(), -canvas.getY())
                            .scaled(1.0f / canvas.getWidth(), 1.0f / canvas.getHeight()));
    return path;
}

const juce::Path& notAllowedIcon()
{
    static const auto kIcon = iconPath(BinaryData::block_svg, BinaryData::block_svgSize);
    return kIcon;
}

const juce::Path& exclamationMarkIcon()
{
    static const auto kIcon = iconPath(BinaryData::priority_high_svg, BinaryData::priority_high_svgSize);
    return kIcon;
}

const juce::Path& checkIcon()
{
    static const auto kIcon = iconPath(BinaryData::check_svg, BinaryData::check_svgSize);
    return kIcon;
}

const juce::Path& expandMoreIcon()
{
    static const auto kIcon = iconPath(BinaryData::expand_more_svg, BinaryData::expand_more_svgSize);
    return kIcon;
}

const juce::Path& playIcon()
{
    static const auto kIcon = iconPath(BinaryData::play_arrow_svg, BinaryData::play_arrow_svgSize);
    return kIcon;
}

const juce::Path& stopIcon()
{
    static const auto kIcon = iconPath(BinaryData::stop_svg, BinaryData::stop_svgSize);
    return kIcon;
}

const juce::Path& playOrStopIcon(const bool playing)
{
    return playing ? stopIcon() : playIcon();
}

const juce::Path& closeIcon()
{
    static const auto kIcon = iconPath(BinaryData::close_svg, BinaryData::close_svgSize);
    return kIcon;
}

const juce::Path& unfoldMoreIcon()
{
    static const auto kIcon = iconPath(BinaryData::unfold_more_svg, BinaryData::unfold_more_svgSize);
    return kIcon;
}

const juce::Path& recordIcon()
{
    static const auto kIcon = iconPath(BinaryData::fiber_manual_record_svg, BinaryData::fiber_manual_record_svgSize);
    return kIcon;
}

juce::Colour enabledColour(const juce::Colour colour, const bool enabled)
{
    return colour.withMultipliedAlpha(enabled ? 1.0f : Metrics::kDisabledAlpha);
}

void fillIcon(const juce::Graphics& g, const juce::Path& icon, const juce::Rectangle<float> area)
{
    const auto side = std::min(area.getWidth(), area.getHeight());
    const auto square = area.withSizeKeepingCentre(side, side);
    g.fillPath(icon, juce::AffineTransform::scale(side).translated(square.getPosition()));
}

float iconSideFor(const juce::Component& component, const float iconSize)
{
    return iconSize * Metrics::kIconCanvasScale * fontScaleOf(component);
}

void fillSwatch(const juce::Graphics& g, const juce::Rectangle<float> area)
{
    const auto side = std::min(area.getWidth(), area.getHeight());
    g.fillRoundedRectangle(area.withSizeKeepingCentre(side, side), Metrics::kSwatchCornerRadius);
}

juce::Path topRoundedEdge(const juce::Rectangle<float> area)
{
    juce::Path edge;
    edge.startNewSubPath(area.getBottomLeft());
    edge.lineTo(area.getX(), area.getY() + Metrics::kCornerRadius);
    edge.quadraticTo(area.getTopLeft(), {area.getX() + Metrics::kCornerRadius, area.getY()});
    edge.lineTo(area.getRight() - Metrics::kCornerRadius, area.getY());
    edge.quadraticTo(area.getTopRight(), {area.getRight(), area.getY() + Metrics::kCornerRadius});
    edge.lineTo(area.getBottomRight());
    return edge;
}

void strokeInside(const juce::Graphics& g, const juce::Rectangle<float> area, const float cornerRadius,
                  const float lineWidth)
{
    g.drawRoundedRectangle(area.reduced(lineWidth / 2), cornerRadius - lineWidth / 2, lineWidth);
}

void paintSelectionRing(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                        const float cornerRadius, const PixelGrid& pixels)
{
    const auto ringWidth = pixels.size(Metrics::kSelectionRingWidth);
    g.setColour(palette.selectionRing);
    strokeInside(g, area, cornerRadius, ringWidth);
    g.setColour(palette.background);
    strokeInside(g, area.reduced(ringWidth), cornerRadius - ringWidth, pixels.size(Metrics::kOutlineWidth));
}

void drawFocusRingAround(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> shape,
                         const float cornerRadius)
{
    constexpr float kRingCentreOutset = Metrics::kFocusRingGap + Metrics::kOutlineWidth / 2;
    g.setColour(palette.focus);
    g.drawRoundedRectangle(shape.expanded(kRingCentreOutset), cornerRadius + kRingCentreOutset, Metrics::kOutlineWidth);
}

void strokeDashed(const juce::Graphics& g, const juce::Path& path, const float lineWidth)
{
    constexpr std::array kDashLengths{5.0f, 4.0f};
    juce::Path dashed;
    juce::PathStrokeType(lineWidth).createDashedStroke(dashed, path, kDashLengths.data(),
                                                       static_cast<std::int32_t>(kDashLengths.size()));
    g.fillPath(dashed);
}

void drawTabLabel(juce::Graphics& g, const juce::TabBarButton& button, const juce::Rectangle<float> area,
                  const bool isMouseOver)
{
    const auto& palette = paletteOf(button);
    g.setColour(button.isFrontTab() || isMouseOver ? palette.text : palette.secondaryText);
    g.setFont(textFont(button));
    g.drawText(button.getButtonText(), area, juce::Justification::centred);
}

juce::Rectangle<std::int32_t> viewContent(const juce::Component& view)
{
    return view.getLocalBounds().reduced(Metrics::kGutter, 0).withTrimmedBottom(Metrics::kGap);
}

juce::Component& popupHostOf(const juce::Component& component)
{
    if (auto* editor = component.findParentComponentOfClass<juce::AudioProcessorEditor>())
    {
        return *editor;
    }
    return *component.getTopLevelComponent();
}

juce::PopupMenu themedMenu(const juce::Component& owner)
{
    juce::PopupMenu menu;
    menu.setLookAndFeel(&owner.getLookAndFeel());
    return menu;
}

void showButtonMenu(juce::Button& button, juce::PopupMenu menu, std::function<void(std::int32_t)> onChoose)
{
    button.setToggleState(true, juce::dontSendNotification);
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(&button),
        [safe = juce::Component::SafePointer(&button), choose = std::move(onChoose)](const std::int32_t item)
        {
            if (safe == nullptr)
            {
                return;
            }
            safe->setToggleState(false, juce::dontSendNotification);
            if (choose)
            {
                choose(item);
            }
        });
}

juce::PopupMenu::Options dropdownListOptions(juce::Component& field, const std::int32_t selectedItemId)
{
    return juce::PopupMenu::Options()
        .withTargetComponent(&field)
        .withTargetScreenArea(field.localAreaToGlobal(field.getLocalBounds().expanded(0, Metrics::kFieldPopupGap)))
        .withMinimumWidth(field.getWidth())
        .withMaximumNumColumns(1)
        .withInitiallySelectedItem(selectedItemId);
}

bool isDragAndDropActiveIn(juce::Component& component)
{
    const auto* container = juce::DragAndDropContainer::findParentDragContainerFor(&component);
    return container != nullptr && container->isDragAndDropActive();
}

void disableClickFocus(juce::Component& component, const TabStop tabStop)
{
    if (tabStop == TabStop::Remove)
    {
        component.setWantsKeyboardFocus(false);
    }
    component.setMouseClickGrabsKeyboardFocus(false);
    for (auto* child : component.getChildren())
    {
        disableClickFocus(*child, tabStop);
    }
}

void restoreFocus(juce::Component* const component)
{
    if (component != nullptr && component->isShowing())
    {
        component->grabKeyboardFocus();
    }
}

void centreTextVertically(juce::TextEditor& editor, const juce::Justification justification)
{
    editor.setJustification(justification);
    editor.setIndents(editor.getLeftIndent(), 0);
}

void paintPopupBody(juce::Graphics& g, const Palette& palette, const juce::Path& body)
{
    paintPopupBody(g, palette, body, palette.popupOutline);
}

void paintPopupBody(juce::Graphics& g, const Palette& palette, const juce::Path& body, const juce::Colour outline)
{
    g.setColour(palette.surfaceBottom);
    g.fillPath(body);
    g.setColour(outline);
    g.strokePath(body, juce::PathStrokeType(Metrics::kOutlineWidth));
}

void paintPopupBox(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area)
{
    paintPopupBox(g, palette, area, palette.popupOutline);
}

void paintPopupBox(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                   const juce::Colour outline)
{
    juce::Path body;
    body.addRoundedRectangle(area.reduced(Metrics::kOutlineWidth / 2), Metrics::kCornerRadius);
    paintPopupBody(g, palette, body, outline);
}

// The thumb is centred in its band, so the band extends a gap past the content to put the thumb at its edge.
void setScrollAreaBounds(juce::Component& scrolled, juce::Viewport& viewport,
                         const juce::Rectangle<std::int32_t> content)
{
    const auto gap = scaledToFont(scrolled, Metrics::kGap);
    scrolled.setBounds(content.withTrimmedRight(-gap));
    viewport.setScrollBarThickness(scaledToFont(scrolled, Metrics::kScrollThumbThickness) + 2 * gap);
}

void setScrollAreaBounds(juce::Viewport& viewport, const juce::Rectangle<std::int32_t> content)
{
    setScrollAreaBounds(viewport, viewport, content);
}

void autoScrollParentViewport(const juce::Component& content, const juce::Point<float> position,
                              const std::int32_t edgeSize)
{
    if (auto* viewport = content.findParentComponentOfClass<juce::Viewport>())
    {
        const auto positionInViewport = viewport->getLocalPoint(&content, position).toInt();
        viewport->autoScroll(positionInViewport.x, positionInViewport.y, edgeSize,
                             scaledToFont(content, Metrics::kAutoScrollSpeed));
    }
}

void fillPanel(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area)
{
    g.setColour(paletteOf(component).panel);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);
}

void drawTitle(juce::Graphics& g, const juce::Component& component, const juce::String& title,
               const juce::Rectangle<std::int32_t> area)
{
    g.setColour(paletteOf(component).text);
    g.setFont(titleFont(component));
    g.drawText(title, area, juce::Justification::centredLeft, false);
}

juce::Font scaledFont(const juce::Component& component, const float emPixels, const FontWeight weight)
{
    return fontOf(emPixels * fontScaleOf(component), weight);
}

juce::Font textFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kFontSize);
}

juce::Font smallFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kSmallFontSize);
}

juce::Font boldFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kFontSize, FontWeight::Bold);
}

juce::Font titleFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kTitleFontSize, FontWeight::Bold);
}

juce::Font chordNameFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kChordNameFontSize, FontWeight::Bold);
}

juce::Font numeralFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kNumeralFontSize, FontWeight::Medium);
}

juce::Font smallBoldFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kSmallFontSize, FontWeight::Bold);
}

std::int32_t scaledToFont(const juce::Component& component, const std::int32_t pixels)
{
    return scaledPixels(static_cast<float>(pixels), fontScaleOf(component));
}

float scaledLength(const juce::Component& component, const std::int32_t pixels)
{
    return static_cast<float>(scaledToFont(component, pixels));
}

PixelGrid pixelGridOf(const juce::Graphics& g, const juce::Component& component)
{
    const auto origin = component.getTopLevelComponent()->getLocalPoint(&component, juce::Point<float>{});
    return {.scale = g.getInternalContext().getPhysicalPixelScaleFactor(), .originX = origin.x, .originY = origin.y};
}

juce::Rectangle<float> snappedToPixels(const PixelGrid& pixels, const juce::Rectangle<float> area)
{
    return juce::Rectangle<float>::leftTopRightBottom(pixels.x(area.getX()), pixels.y(area.getY()),
                                                      pixels.x(area.getRight()), pixels.y(area.getBottom()));
}

} // namespace guitarcomposer::plugin
