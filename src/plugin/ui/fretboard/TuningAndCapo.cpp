// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/TuningAndCapo.h"

#include "plugin/ui/Theme.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kTuningLabel = "Tuning";
constexpr auto kCapoLabel = "Capo";
constexpr std::int32_t kLabelWidth = 46;
constexpr std::int32_t kFieldWidth = 190;
constexpr std::int32_t kRowCount = 2;
// The popup around this content already keeps its own inset.
constexpr std::int32_t kPadding = Metrics::kGutter - Metrics::kPopupInset;

std::int32_t labelWidth(const juce::Component& component)
{
    const auto font = textFont(component);
    return std::max({widthForFont(component, kLabelWidth), textWidth(font, kTuningLabel), textWidth(font, kCapoLabel)});
}

} // namespace

TuningAndCapo::TuningAndCapo(juce::Component& tuning, juce::Component& capo, const juce::Component& owner)
    : tuning_(tuning), capo_(capo), fieldLeft_(labelWidth(owner) + Metrics::kGap),
      rowHeight_(widthForFont(owner, Metrics::kControlHeight))
{
    addAndMakeVisible(tuning_);
    addAndMakeVisible(capo_);
    const auto width = fieldLeft_ + widthForFont(owner, kFieldWidth);
    const auto height = kRowCount * rowHeight_ + (kRowCount - 1) * Metrics::kGap;
    setSize(width + 2 * kPadding, height + 2 * kPadding);
}

juce::Rectangle<std::int32_t> TuningAndCapo::rowArea(const std::int32_t row) const
{
    return getLocalBounds().reduced(kPadding).withHeight(rowHeight_).translated(0, row * (rowHeight_ + Metrics::kGap));
}

void TuningAndCapo::resized()
{
    tuning_.setBounds(rowArea(0).withTrimmedLeft(fieldLeft_));
    capo_.setBounds(rowArea(1).withTrimmedLeft(fieldLeft_));
}

void TuningAndCapo::paint(juce::Graphics& g)
{
    g.setColour(paletteOf(*this).parchment);
    g.setFont(textFont(*this));
    g.drawText(kTuningLabel, rowArea(0), juce::Justification::centredLeft, false);
    g.drawText(kCapoLabel, rowArea(1), juce::Justification::centredLeft, false);
}

} // namespace guitarcomposer::plugin
