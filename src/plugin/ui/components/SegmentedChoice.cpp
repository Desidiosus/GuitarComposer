// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SegmentedChoice.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kSegmentRadioGroup = 1;

} // namespace

SegmentedChoice::Segment::Segment(const Option& option, const bool hasDivider)
    : Button(option.name), examples_(option.examples), hasDivider_(hasDivider)
{
    setButtonText(option.name);
    setRadioGroupId(kSegmentRadioGroup);
    setClickingTogglesState(true);
}

std::int32_t SegmentedChoice::Segment::preferredWidth() const
{
    return std::max(textWidth(textFont(*this), getButtonText()), textWidth(smallFont(*this), examples_)) +
           2 * Metrics::kSegmentPadding;
}

void SegmentedChoice::Segment::paintButton(juce::Graphics& g, bool, bool)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds();
    const bool chosen = getToggleState();
    if (chosen)
    {
        g.setColour(palette.selection);
        g.fillRoundedRectangle(area.toFloat().reduced(1.0f), Metrics::kCornerRadius - 2);
    }
    else if (hasDivider_)
    {
        g.setColour(palette.outline);
        g.drawVerticalLine(0, 4.0f, static_cast<float>(getHeight() - 4));
    }
    if (hasKeyboardFocus(false))
    {
        g.setColour(palette.focus);
        g.drawRoundedRectangle(area.toFloat().reduced(1.5f), Metrics::kCornerRadius - 2, 1.0f);
    }
    const auto textColour = chosen ? palette.onSelection : palette.text;
    g.setColour(textColour);
    g.setFont(textFont(*this));
    if (examples_.isEmpty())
    {
        g.drawText(getButtonText(), area, juce::Justification::centred);
        return;
    }
    auto lines = area.reduced(0, Metrics::kTwoLineInset);
    const auto nameLine = lines.removeFromTop(lines.getHeight() / 2);
    g.drawText(getButtonText(), nameLine.withTrimmedBottom(Metrics::kExamplesGap / 2),
               juce::Justification::centredBottom);
    lines.removeFromTop(Metrics::kExamplesGap / 2);
    g.setColour(textColour.withMultipliedAlpha(0.75f));
    g.setFont(smallFont(*this));
    g.drawText(examples_, lines, juce::Justification::centredTop);
}

SegmentedChoice::SegmentedChoice(const std::vector<Option>& options)
{
    for (std::size_t index = 0; index < options.size(); ++index)
    {
        auto& segment = *segments_.emplace_back(std::make_unique<Segment>(options[index], index > 0));
        segment.onClick = [this, index = static_cast<std::int32_t>(index)] { segmentClicked(index); };
        addAndMakeVisible(segment);
    }
    setSelectedIndex(0);
}

void SegmentedChoice::setSelectedIndex(const std::int32_t index)
{
    selected_ = index;
    for (std::size_t segment = 0; segment < segments_.size(); ++segment)
    {
        segments_[segment]->setToggleState(std::cmp_equal(segment, index), juce::dontSendNotification);
    }
}

void SegmentedChoice::segmentClicked(const std::int32_t index)
{
    if (index != selected_)
    {
        selected_ = index;
        selectionChanged(index);
    }
}

juce::Point<std::int32_t> SegmentedChoice::preferredSize() const
{
    std::int32_t width = 0;
    for (const auto& segment : segments_)
    {
        width += segment->preferredWidth();
    }
    const bool hasExamples = std::ranges::any_of(segments_, [](const auto& segment) { return segment->hasExamples(); });
    const std::int32_t twoLineHeight = juce::roundToInt(textFont(*this).getHeight() + smallFont(*this).getHeight()) +
                                       Metrics::kExamplesGap + 2 * Metrics::kTwoLineInset;
    return {width, hasExamples ? std::max(Metrics::kTwoLineControlHeight, twoLineHeight) : Metrics::kControlHeight};
}

void SegmentedChoice::resized()
{
    std::int32_t x = 0;
    for (const auto& segment : segments_)
    {
        segment->setBounds(x, 0, segment->preferredWidth(), getHeight());
        x += segment->getWidth();
    }
}

void SegmentedChoice::paint(juce::Graphics& g)
{
    g.setColour(paletteOf(*this).raised);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), Metrics::kCornerRadius - 1);
}

void SegmentedChoice::paintOverChildren(juce::Graphics& g)
{
    g.setColour(paletteOf(*this).outline);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), Metrics::kCornerRadius - 1, 1.0f);
}

} // namespace guitarcomposer::plugin
