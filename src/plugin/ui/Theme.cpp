// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kTabUnderlineHeight = 2.0f;

const Palette kDarkPalette{.background = juce::Colour(0xff1e2126),
                           .panel = juce::Colour(0xff15171b),
                           .raised = juce::Colour(0xff2a2e35),
                           .outline = juce::Colour(0xff3a404a),
                           .text = juce::Colour(0xffd8dde3),
                           .dimText = juce::Colour(0xff8a94a3),
                           .accent = juce::Colour(0xffe0a33a),
                           .selection = juce::Colour(0xff4b7bd1),
                           .onSelection = juce::Colours::white,
                           .control = juce::Colour(0xff3a404a),
                           .controlHover = juce::Colour(0xff4a525e),
                           .scaleNote = juce::Colour(0xff2f5a46),
                           .scaleRoot = juce::Colour(0xff3fa36f)};

const Palette kLightPalette{.background = juce::Colour(0xfff4f5f7),
                            .panel = juce::Colour(0xffe6e8ec),
                            .raised = juce::Colour(0xffffffff),
                            .outline = juce::Colour(0xffc4c9d1),
                            .text = juce::Colour(0xff1f2329),
                            .dimText = juce::Colour(0xff5d6672),
                            .accent = juce::Colour(0xffc7841a),
                            .selection = juce::Colour(0xff3b6cc4),
                            .onSelection = juce::Colours::white,
                            .control = juce::Colour(0xffd5d9df),
                            .controlHover = juce::Colour(0xffc4c9d1),
                            .scaleNote = juce::Colour(0xffcfe9da),
                            .scaleRoot = juce::Colour(0xff3fa36f)};

juce::LookAndFeel_V4::ColourScheme schemeFor(const Palette& palette)
{
    return {palette.background, palette.raised,      palette.raised,    palette.outline, palette.text,
            palette.selection,  palette.onSelection, palette.selection, palette.text};
}

const Palette& paletteFor(const ColourTheme theme)
{
    return theme == ColourTheme::Light ? kLightPalette : kDarkPalette;
}

} // namespace

ThemedLookAndFeel::ThemedLookAndFeel()
{
    setTheme(ColourTheme::Dark);
}

void ThemedLookAndFeel::setTheme(const ColourTheme theme)
{
    current_ = &paletteFor(theme);
    setColourScheme(schemeFor(*current_));
}

void ThemedLookAndFeel::drawTabButton(juce::TabBarButton& button, juce::Graphics& g, const bool isMouseOver,
                                      bool)
{
    const auto area = button.getLocalBounds().toFloat();
    const bool front = button.isFrontTab();
    g.setColour(front || isMouseOver ? current_->text : current_->dimText);
    g.setFont(textFont());
    g.drawText(button.getButtonText(), area, juce::Justification::centred);
    if (front)
    {
        g.setColour(current_->accent);
        g.fillRect(area.withTop(area.getBottom() - kTabUnderlineHeight));
    }
}

const Palette& paletteOf(const juce::Component& component)
{
    if (const auto* themed = dynamic_cast<const ThemedLookAndFeel*>(&component.getLookAndFeel()))
    {
        return themed->palette();
    }
    return kDarkPalette;
}

} // namespace guitarcomposer::plugin
