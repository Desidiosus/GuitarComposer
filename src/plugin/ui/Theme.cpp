// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Theme.h"

#include "BinaryData.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kPopupShadowAlpha = 0.5f;
constexpr std::int32_t kPopupShadowRadius = 8;
constexpr std::int32_t kPopupShadowOffset = 2;

const auto kDarkFretboardColours =
    std::to_array<FretboardColours>({FretboardColours{.scaleText = juce::Colour(0xffd9b46a),
                                                      .rootText = juce::Colour(0xffffe2a6),
                                                      .chordFill = juce::Colour(0xff3a3020),
                                                      .onChordFill = juce::Colour(0xffe6c27d),
                                                      .playedFill = juce::Colour(0xff8f6d2e),
                                                      .onPlayedFill = juce::Colour(0xfffff4dd)},
                                     FretboardColours{.scaleText = juce::Colour(0xff6fcfa5),
                                                      .rootText = juce::Colour(0xffb4f5d6),
                                                      .chordFill = juce::Colour(0xff1d3a2f),
                                                      .onChordFill = juce::Colour(0xff8fe0bb),
                                                      .playedFill = juce::Colour(0xff2f7d5c),
                                                      .onPlayedFill = juce::Colour(0xffeafff5)},
                                     FretboardColours{.scaleText = juce::Colour(0xff57a0ff),
                                                      .rootText = juce::Colour(0xffb3d5ff),
                                                      .chordFill = juce::Colour(0xff122a52),
                                                      .onChordFill = juce::Colour(0xff7ab5ff),
                                                      .playedFill = juce::Colour(0xff2c6ae0),
                                                      .onPlayedFill = juce::Colour(0xfff2f7ff)},
                                     FretboardColours{.scaleText = juce::Colour(0xffa99cf0),
                                                      .rootText = juce::Colour(0xffd8d0ff),
                                                      .chordFill = juce::Colour(0xff2c2847),
                                                      .onChordFill = juce::Colour(0xffbfb4ff),
                                                      .playedFill = juce::Colour(0xff5f52a8),
                                                      .onPlayedFill = juce::Colour(0xfff2efff)},
                                     FretboardColours{.scaleText = juce::Colour(0xffe08a9e),
                                                      .rootText = juce::Colour(0xffffc4d1),
                                                      .chordFill = juce::Colour(0xff3f2229),
                                                      .onChordFill = juce::Colour(0xfff0a5b6),
                                                      .playedFill = juce::Colour(0xff9a4458),
                                                      .onPlayedFill = juce::Colour(0xfffff0f3)}});

const auto kLightFretboardColours =
    std::to_array<FretboardColours>({FretboardColours{.scaleText = juce::Colour(0xff8a6514),
                                                      .rootText = juce::Colour(0xff5c4205),
                                                      .chordFill = juce::Colour(0xfff1e3c4),
                                                      .onChordFill = juce::Colour(0xff6e5112),
                                                      .playedFill = juce::Colour(0xffb8892f),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xff1f8a5b),
                                                      .rootText = juce::Colour(0xff0d5c3a),
                                                      .chordFill = juce::Colour(0xffd3efe2),
                                                      .onChordFill = juce::Colour(0xff1b6e49),
                                                      .playedFill = juce::Colour(0xff2f9d6e),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xff1f66d1),
                                                      .rootText = juce::Colour(0xff0d3f8f),
                                                      .chordFill = juce::Colour(0xffd7e6fd),
                                                      .onChordFill = juce::Colour(0xff1a56b0),
                                                      .playedFill = juce::Colour(0xff2c6ae0),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xff5b4bc4),
                                                      .rootText = juce::Colour(0xff3a2d8f),
                                                      .chordFill = juce::Colour(0xffe3dffb),
                                                      .onChordFill = juce::Colour(0xff4b3db0),
                                                      .playedFill = juce::Colour(0xff6a5bd0),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xffb8435d),
                                                      .rootText = juce::Colour(0xff7f2338),
                                                      .chordFill = juce::Colour(0xfff7dbe2),
                                                      .onChordFill = juce::Colour(0xff9c3550),
                                                      .playedFill = juce::Colour(0xffc2566f),
                                                      .onPlayedFill = juce::Colour(0xffffffff)}});

const Palette kDarkPalette{.background = juce::Colour(0xff1e2126),
                           .panel = juce::Colour(0xff15171b),
                           .raised = juce::Colour(0xff2a2e35),
                           .rowStripe = juce::Colour(0xff30353d),
                           .outline = juce::Colour(0xff3a404a),
                           .popupOutline = juce::Colour(0xff9a9996),
                           .text = juce::Colour(0xffd8dde3),
                           .dimText = juce::Colour(0xff8a94a3),
                           .accent = juce::Colour(0xffe0a33a),
                           .focus = juce::Colour(0xff7d8796),
                           .selection = juce::Colour(0xff4b7bd1),
                           .onSelection = juce::Colours::white,
                           .control = juce::Colour(0xff3a404a),
                           .controlHover = juce::Colour(0xff4a525e),
                           .dim = juce::Colours::black.withAlpha(0.55f),
                           .scaleNote = juce::Colour(0xff2f5a46),
                           .scaleRoot = juce::Colour(0xff3fa36f),
                           .onScaleRoot = juce::Colour(0xff08150e),
                           .outsideNote = juce::Colour(0xff454c57),
                           .fretWire = juce::Colour(0xff6b5a45),
                           .nut = juce::Colour(0xffdddddd),
                           .capoBar = juce::Colour(0xff8b929c),
                           .blockedFret = juce::Colour(0xff17191d),
                           .inlay = juce::Colour(0xff5d6672),
                           .hoverCell = juce::Colour(0xff3a404a),
                           .onHoverCell = juce::Colour(0xffe3e7ec),
                           .known = juce::Colour(0xff9bd17f),
                           .inScaleChord = juce::Colour(0xff4b7bd1),
                           .onInScaleChord = juce::Colours::white,
                           .oneNoteOutsideChord = juce::Colour(0xff5f7391),
                           .outsideScaleChord = juce::Colour(0xff4d545f),
                           .onChordCard = juce::Colours::white,
                           .selectedOutline = juce::Colours::white,
                           .pastSectionShade = juce::Colour(0xa614161a),
                           .error = juce::Colour(0xffd9534f),
                           .sectionPanel = juce::Colour(0xff343a44),
                           .closedTab = juce::Colour(0xff24282e),
                           .selectedTab = juce::Colour(0xff2c3a4e),
                           .tabLine = juce::Colour(0xff4a515c),
                           .noRoleLine = juce::Colour(0xff5d6672),
                           .fretboard = kDarkFretboardColours};

const Palette kLightPalette{.background = juce::Colour(0xfff4f5f7),
                            .panel = juce::Colour(0xffe6e8ec),
                            .raised = juce::Colour(0xffffffff),
                            .rowStripe = juce::Colour(0xfff1f3f6),
                            .outline = juce::Colour(0xffc4c9d1),
                            .popupOutline = juce::Colour(0xff8b929c),
                            .text = juce::Colour(0xff1f2329),
                            .dimText = juce::Colour(0xff5d6672),
                            .accent = juce::Colour(0xffc7841a),
                            .focus = juce::Colour(0xff8c95a2),
                            .selection = juce::Colour(0xff3b6cc4),
                            .onSelection = juce::Colours::white,
                            .control = juce::Colour(0xffd5d9df),
                            .controlHover = juce::Colour(0xffc4c9d1),
                            .dim = juce::Colours::black.withAlpha(0.35f),
                            .scaleNote = juce::Colour(0xffcfe9da),
                            .scaleRoot = juce::Colour(0xff3fa36f),
                            .onScaleRoot = juce::Colour(0xff08150e),
                            .outsideNote = juce::Colour(0xffb8bec7),
                            .fretWire = juce::Colour(0xffb89f80),
                            .nut = juce::Colour(0xff8a8f98),
                            .capoBar = juce::Colour(0xff6b7280),
                            .blockedFret = juce::Colour(0xffd5d9df),
                            .inlay = juce::Colour(0xffa3abb6),
                            .hoverCell = juce::Colour(0xffd5d9df),
                            .onHoverCell = juce::Colour(0xff1f2329),
                            .known = juce::Colour(0xff3f8f4a),
                            .inScaleChord = juce::Colour(0xff3b6cc4),
                            .onInScaleChord = juce::Colours::white,
                            .oneNoteOutsideChord = juce::Colour(0xffa8bad3),
                            .outsideScaleChord = juce::Colour(0xffc9ced6),
                            .onChordCard = juce::Colour(0xff1f2329),
                            .selectedOutline = juce::Colour(0xff1f2329),
                            .pastSectionShade = juce::Colour(0x80c4c9d1),
                            .error = juce::Colour(0xffc9302c),
                            .sectionPanel = juce::Colour(0xffffffff),
                            .closedTab = juce::Colour(0xffdfe2e7),
                            .selectedTab = juce::Colour(0xffe3edf9),
                            .tabLine = juce::Colour(0xffc4c9d1),
                            .noRoleLine = juce::Colour(0xffa3abb6),
                            .fretboard = kLightFretboardColours};

juce::LookAndFeel_V4::ColourScheme schemeFor(const Palette& palette)
{
    return {palette.background, palette.raised,      palette.raised,    palette.outline, palette.text,
            palette.selection,  palette.onSelection, palette.selection, palette.text};
}

const Palette& paletteFor(const ColourTheme theme)
{
    return theme == ColourTheme::Light ? kLightPalette : kDarkPalette;
}

const ThemedLookAndFeel* themedOf(const juce::Component& component)
{
    return dynamic_cast<const ThemedLookAndFeel*>(&component.getLookAndFeel());
}

float fontScaleOf(const juce::Component& component)
{
    const auto* themed = themedOf(component);
    return themed != nullptr ? themed->fontScale() : 1.0f;
}

constexpr std::size_t kFontWeightCount = std::to_underlying(FontWeight::Bold) + 1;

juce::Typeface::Ptr typefaceFrom(const char* data, const std::int32_t size)
{
    return juce::Typeface::createSystemTypefaceFor(data, static_cast<std::size_t>(size));
}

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

const FretboardColours& fretboardColours(const Palette& palette, const FretboardColour colour)
{
    return palette.fretboard.at(std::to_underlying(colour));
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
    setColour(juce::Label::backgroundWhenEditingColourId, current_->background);
    setColour(juce::Label::outlineWhenEditingColourId, current_->focus);
    setColour(juce::TextEditor::focusedOutlineColourId, current_->focus);
    setColour(juce::ScrollBar::thumbColourId, current_->controlHover);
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
    g.setColour(current_->selection);
    g.fillRect(track.withLeft(minSliderPos).withRight(maxSliderPos));
    for (const float position : {minSliderPos, maxSliderPos})
    {
        const auto thumb = juce::Rectangle(2.0f * Metrics::kRangeThumbRadius, 2.0f * Metrics::kRangeThumbRadius)
                               .withCentre({position, track.getCentreY()});
        g.setColour(current_->onSelection);
        g.fillEllipse(thumb);
        g.setColour(slider.hasKeyboardFocus(false) ? current_->focus : current_->outline);
        g.drawEllipse(thumb.reduced(0.5f), 1.0f);
    }
}

juce::Font ThemedLookAndFeel::controlFont(const FontWeight weight) const
{
    return fontOf(Metrics::kFontSize * fontScale_, weight);
}

juce::Label* ThemedLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* box = LookAndFeel_V4::createSliderTextBox(slider);
    box->setFont(controlFont());
    box->onEditorShow = [box] { centreTextVertically(*box->getCurrentTextEditor(), juce::Justification::centred); };
    return box;
}

juce::Font ThemedLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return controlFont();
}

void ThemedLookAndFeel::drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path,
                                                 juce::Image& cachedImage)
{
    if (cachedImage.isNull())
    {
        cachedImage = juce::Image(juce::Image::ARGB, box.getWidth(), box.getHeight(), true);
        juce::Graphics shadow(cachedImage);
        popupShadow().drawForPath(shadow, path);
    }
    g.setOpacity(1.0f);
    g.drawImageAt(cachedImage, 0, 0);
    paintPopupBody(g, *current_, path);
}

juce::Font ThemedLookAndFeel::getPopupMenuFont()
{
    return controlFont();
}

void ThemedLookAndFeel::drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<std::int32_t>& area,
                                                   const juce::String& name)
{
    g.setFont(controlFont(FontWeight::Bold));
    g.setColour(findColour(juce::PopupMenu::headerTextColourId));
    g.drawText(name, area.withTrimmedLeft(Metrics::kTextInset), juce::Justification::centredLeft);
}

juce::Font ThemedLookAndFeel::getTextButtonFont(juce::TextButton&, std::int32_t)
{
    return controlFont();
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
        g.setColour(current_->accent);
        g.fillRect(area.withTop(area.getBottom() - Metrics::kTabUnderlineHeight));
    }
}

const Palette& paletteOf(const juce::Component& component)
{
    if (const auto* themed = themedOf(component))
    {
        return themed->palette();
    }
    return kDarkPalette;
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

void fillIcon(const juce::Graphics& g, const juce::Path& icon, const juce::Rectangle<float> area)
{
    const auto side = std::min(area.getWidth(), area.getHeight());
    const auto square = area.withSizeKeepingCentre(side, side);
    g.fillPath(icon, juce::AffineTransform::scale(side).translated(square.getPosition()));
}

void drawCloseIcon(const juce::Graphics& g, const juce::Rectangle<float> area)
{
    static const auto kIcon = iconPath(BinaryData::close_svg, BinaryData::close_svgSize);
    fillIcon(g, kIcon, area);
}

juce::Path topRoundedEdge(const juce::Rectangle<float> area)
{
    constexpr float kRadius = Metrics::kCornerRadius;
    juce::Path edge;
    edge.startNewSubPath(area.getBottomLeft());
    edge.lineTo(area.getX(), area.getY() + kRadius);
    edge.quadraticTo(area.getTopLeft(), {area.getX() + kRadius, area.getY()});
    edge.lineTo(area.getRight() - kRadius, area.getY());
    edge.quadraticTo(area.getTopRight(), {area.getRight(), area.getY() + kRadius});
    edge.lineTo(area.getBottomRight());
    return edge;
}

void strokeDashed(const juce::Graphics& g, const juce::Path& path, const float lineWidth)
{
    constexpr std::array kDashLengths{5.0f, 4.0f};
    juce::Path dashed;
    juce::PathStrokeType(lineWidth).createDashedStroke(dashed, path, kDashLengths.data(), kDashLengths.size());
    g.fillPath(dashed);
}

void drawTabLabel(juce::Graphics& g, const juce::TabBarButton& button, const juce::Rectangle<float> area,
                  const bool isMouseOver)
{
    const auto& palette = paletteOf(button);
    g.setColour(button.isFrontTab() || isMouseOver ? palette.text : palette.dimText);
    g.setFont(textFont(button));
    g.drawText(button.getButtonText(), area, juce::Justification::centred);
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

bool isDragAndDropActiveIn(juce::Component& component)
{
    const auto* container = juce::DragAndDropContainer::findParentDragContainerFor(&component);
    return container != nullptr && container->isDragAndDropActive();
}

void leaveFocusAlone(juce::Component& component)
{
    component.setWantsKeyboardFocus(false);
    component.setMouseClickGrabsKeyboardFocus(false);
    for (auto* child : component.getChildren())
    {
        leaveFocusAlone(*child);
    }
}

void centreTextVertically(juce::TextEditor& editor, const juce::Justification justification)
{
    editor.setJustification(justification);
    editor.setIndents(editor.getLeftIndent(), 0);
}

juce::DropShadow popupShadow()
{
    return {juce::Colours::black.withAlpha(kPopupShadowAlpha), kPopupShadowRadius, {0, kPopupShadowOffset}};
}

void paintPopupBody(juce::Graphics& g, const Palette& palette, const juce::Path& body)
{
    g.setColour(palette.raised);
    g.fillPath(body);
    g.setColour(palette.popupOutline);
    g.strokePath(body, juce::PathStrokeType(Metrics::kOutlineWidth));
}

void fillPanel(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area)
{
    g.setColour(paletteOf(component).raised);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);
}

void drawTitle(juce::Graphics& g, const juce::Component& component, const juce::String& title,
               const juce::Rectangle<std::int32_t> area)
{
    g.setColour(paletteOf(component).text);
    g.setFont(titleFont(component));
    g.drawText(title, area, juce::Justification::centredLeft, false);
}

void fillControl(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area,
                 const bool isMouseOver)
{
    const auto& palette = paletteOf(component);
    g.setColour(isMouseOver ? palette.controlHover : palette.control);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius - 2);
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

juce::Font chordNameFont(const juce::Component& component, const FontWeight weight)
{
    return scaledFont(component, Metrics::kChordNameFontSize, weight);
}

juce::Font numeralFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kNumeralFontSize, FontWeight::Medium);
}

juce::Font smallBoldFont(const juce::Component& component)
{
    return scaledFont(component, Metrics::kSmallFontSize, FontWeight::Bold);
}

std::int32_t widthForFont(const juce::Component& component, const std::int32_t width)
{
    return juce::roundToInt(static_cast<float>(width) * fontScaleOf(component));
}

} // namespace guitarcomposer::plugin
