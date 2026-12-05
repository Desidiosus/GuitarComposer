// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SegmentedChoice.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/SegmentLayout.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>

namespace guitarcomposer::plugin
{

SegmentedChoice::Segment::Segment(const Option& option) : Button(option.name), examples_(option.examples) {}

std::int32_t SegmentedChoice::Segment::preferredWidth() const
{
    return std::max(textWidth(textFont(*this), getButtonText()), textWidth(smallFont(*this), examples_)) +
           2 * widthForFont(*this, Metrics::kSegmentPadding);
}

juce::Colour SegmentedChoice::Segment::textColour(const bool isMouseOver) const
{
    const auto& palette = paletteOf(*this);
    if (getToggleState())
    {
        return palette.onChoiceOn;
    }
    return isMouseOver ? palette.bone : palette.parchment;
}

void SegmentedChoice::Segment::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    if (hasKeyboardFocus(false))
    {
        paintFocusLine(g);
    }
    g.setColour(textColour(isMouseOver));
    if (examples_.isEmpty())
    {
        g.setFont(textFont(*this));
        g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred);
        return;
    }
    paintTwoLines(g);
}

void SegmentedChoice::Segment::paintFocusLine(juce::Graphics& g) const
{
    const auto& palette = paletteOf(*this);
    g.setColour(getToggleState() ? palette.onChoiceOn : palette.focus);
    const auto lineWidth = Metrics::kOutlineWidth;
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(lineWidth / 2), Metrics::kCellFillRadius - lineWidth / 2,
                           lineWidth);
}

void SegmentedChoice::Segment::paintTwoLines(juce::Graphics& g) const
{
    const float scale = fontScaleOf(*this);
    const float nameLine = Metrics::kFontSize * Metrics::kTightLineHeight * scale;
    const float examplesLine = Metrics::kSmallFontSize * Metrics::kTightLineHeight * scale;
    const float gap = Metrics::kExamplesGap * scale;
    const auto area = getLocalBounds().toFloat();
    const float top = area.getCentreY() - (nameLine + gap + examplesLine) / 2;
    g.setFont(textFont(*this));
    g.drawText(getButtonText(), area.withCentre({area.getCentreX(), top + nameLine / 2}), juce::Justification::centred);
    g.setFont(smallFont(*this));
    g.drawText(examples_, area.withCentre({area.getCentreX(), top + nameLine + gap + examplesLine / 2}),
               juce::Justification::centred);
}

// The chosen tile's shadow falls outside the segment, so the well repaints with it.
void SegmentedChoice::Segment::buttonStateChanged()
{
    if (auto* well = getParentComponent())
    {
        well->repaint();
    }
}

SegmentedChoice::SegmentedChoice(const std::vector<Option>& options)
{
    for (const auto& option : options)
    {
        addOption(*segments_.emplace_back(std::make_unique<Segment>(option)));
    }
    setSelectedIndex(0);
}

juce::Point<std::int32_t> SegmentedChoice::preferredSize() const
{
    std::int32_t width = 2 * Metrics::kSegmentInset;
    for (const auto& segment : segments_)
    {
        width += segment->preferredWidth();
    }
    const bool hasExamples = std::ranges::any_of(segments_, [](const auto& segment) { return segment->hasExamples(); });
    return {width, widthForFont(*this, hasExamples ? Metrics::kTwoLineControlHeight : Metrics::kControlHeight)};
}

juce::Rectangle<std::int32_t> SegmentedChoice::tileArea() const
{
    return FieldLook::wellArea(getLocalBounds().toFloat()).toNearestInt().reduced(Metrics::kSegmentInset);
}

void SegmentedChoice::resized()
{
    auto area = tileArea();
    const auto contentWidths = segments_ |
                               std::views::transform([](const auto& segment) { return segment->preferredWidth(); }) |
                               std::ranges::to<std::vector>();
    const auto widths = segmentWidths(contentWidths, area.getWidth());
    for (std::size_t index = 0; index < segments_.size(); ++index)
    {
        segments_[index]->setBounds(area.removeFromLeft(widths[index]));
    }
}

void SegmentedChoice::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    fieldLookOf(*this).paintWell(g, getLocalBounds().toFloat());
    for (const auto& segment : segments_)
    {
        if (segment->getToggleState())
        {
            paintChosenTile(g, palette, segment->getBounds().toFloat());
        }
    }
}

} // namespace guitarcomposer::plugin
