// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ScaleBar.h"

#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kScaleLabel = "Scale";
constexpr auto kDetectedTag = "Detected";
constexpr auto kNoScaleText = "No scale yet: add a chord";
constexpr auto kDetectedHint = "Worked out from the chords.";
constexpr auto kPickedHint = "The scale the song uses.";
constexpr auto kNoScaleHint = "The scale is worked out once you add a chord.";

constexpr std::int32_t kItemGap = 10;
constexpr std::int32_t kTagPadding = 8;
constexpr float kTagLineWidth = 1.0f;
constexpr float kNameFontHeight = 15.0f;
constexpr float kTagHeightPerFontHeight = 1.6f;

const char* hintTextOf(const ScaleBar::Model& model)
{
    if (!model.scaleName)
    {
        return kNoScaleHint;
    }
    return model.detected ? kDetectedHint : kPickedHint;
}

} // namespace

ScaleBar::ScaleBar()
{
    updateHint();
}

void ScaleBar::setModel(Model model)
{
    if (model == model_)
    {
        return;
    }
    model_ = std::move(model);
    updateHint();
    repaint();
}

std::int32_t ScaleBar::preferredHeight() const
{
    return widthForFont(*this, Metrics::kControlHeight) + widthForFont(*this, Metrics::kGutter);
}

void ScaleBar::updateHint()
{
    setHint(*this, {.label = kScaleLabel, .text = hintTextOf(model_)});
}

void ScaleBar::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    auto area = getLocalBounds().toFloat();
    g.setColour(palette.panel);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);

    area.removeFromLeft(static_cast<float>(widthForFont(*this, Metrics::kTextInset)));
    const auto gap = static_cast<float>(widthForFont(*this, kItemGap));
    const auto font = textFont(*this);

    g.setFont(font);
    g.setColour(palette.dimText);
    const juce::String label(kScaleLabel);
    g.drawText(label, area.removeFromLeft(static_cast<float>(textWidth(font, label))), juce::Justification::centredLeft,
               false);
    area.removeFromLeft(gap);

    if (!model_.scaleName)
    {
        g.drawText(kNoScaleText, area, juce::Justification::centredLeft, true);
        return;
    }

    const auto nameFont = fontOfHeight(*this, kNameFontHeight).boldened();
    const auto name = juce::String::fromUTF8(model_.scaleName->c_str());
    g.setFont(nameFont);
    g.setColour(palette.text);
    g.drawText(name, area.removeFromLeft(static_cast<float>(textWidth(nameFont, name))),
               juce::Justification::centredLeft, false);
    if (model_.detected)
    {
        area.removeFromLeft(gap);
        paintDetectedTag(g, area);
    }
}

void ScaleBar::paintDetectedTag(juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto& palette = paletteOf(*this);
    const auto tagFont = smallFont(*this);
    const juce::String tag(kDetectedTag);
    const auto tagWidth = static_cast<float>(textWidth(tagFont, tag) + 2 * widthForFont(*this, kTagPadding));
    const auto tagArea =
        area.removeFromLeft(tagWidth).withSizeKeepingCentre(tagWidth, tagFont.getHeight() * kTagHeightPerFontHeight);
    g.setColour(palette.outline);
    g.drawRoundedRectangle(tagArea, tagArea.getHeight() / 2.0f, kTagLineWidth);
    g.setFont(tagFont);
    g.setColour(palette.dimText);
    g.drawText(tag, tagArea, juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
