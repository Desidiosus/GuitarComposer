// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/FretRegionChoice.h"

#include "engine/guitar/instrument/Tuning.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kFretDigits = 2;
constexpr std::int32_t kMinThumb = 1;

} // namespace

FretRegionChoice::FretRegionChoice()
{
    range_.setRange(0, guitar::kFretLimit, 1);
    range_.onValueChange = [this]
    {
        keepMinimumSize();
        showFrets();
    };
    range_.onDragEnd = [this] { edited(); };
    addAndMakeVisible(range_);
    setUpField(lowField_, [this](const std::int32_t fret)
               { range_.setMinValue(std::clamp(fret, 0, highestLowFret()), juce::dontSendNotification); });
    setUpField(
        highField_, [this](const std::int32_t fret)
        { range_.setMaxValue(std::clamp(fret, lowestHighFret(), guitar::kFretLimit), juce::dontSendNotification); });
    setValue(std::nullopt);
    showFrets();
}

void FretRegionChoice::setUpField(juce::Label& field, std::function<void(std::int32_t)> commitFret)
{
    field.setEditable(true, false, false);
    field.setJustificationType(juce::Justification::centred);
    field.setMouseCursor(juce::MouseCursor::IBeamCursor);
    field.onEditorShow = [&field]
    {
        if (auto* editor = field.getCurrentTextEditor())
        {
            editor->setInputRestrictions(kFretDigits, "0123456789");
            centreTextVertically(*editor, juce::Justification::centred);
        }
    };
    field.onTextChange = [this, &field, commitFret = std::move(commitFret)] { commitTyped(field, commitFret); };
    addAndMakeVisible(field);
}

void FretRegionChoice::commitTyped(const juce::Label& field, const std::function<void(std::int32_t)>& commitFret)
{
    const std::int32_t low = lowFret();
    const std::int32_t high = highFret();
    if (const auto text = field.getText(); text.isNotEmpty())
    {
        commitFret(text.getIntValue());
    }
    showFrets();
    if (low != lowFret() || high != highFret())
    {
        edited();
    }
}

void FretRegionChoice::keepMinimumSize()
{
    if (range_.getThumbBeingDragged() == kMinThumb)
    {
        range_.setMinValue(std::min(lowFret(), highestLowFret()), juce::dontSendNotification);
    }
    else
    {
        range_.setMaxValue(std::max(highFret(), lowestHighFret()), juce::dontSendNotification);
    }
}

void FretRegionChoice::showFrets()
{
    lowField_.setText(juce::String(lowFret()), juce::dontSendNotification);
    highField_.setText(juce::String(highFret()), juce::dontSendNotification);
}

void FretRegionChoice::setValue(const std::optional<guitar::FretRegion>& region)
{
    const auto [low, high] = region.value_or(guitar::FretRegion{.low = 0, .high = guitar::kFretLimit});
    if (low == lowFret() && high == highFret())
    {
        return;
    }
    range_.setMinAndMaxValues(low, high, juce::dontSendNotification);
    showFrets();
}

std::int32_t FretRegionChoice::lowFret() const
{
    return juce::roundToInt(range_.getMinValue());
}

std::int32_t FretRegionChoice::highFret() const
{
    return juce::roundToInt(range_.getMaxValue());
}

std::int32_t FretRegionChoice::highestLowFret() const
{
    return highFret() - guitar::kMinRegionFrets + 1;
}

std::int32_t FretRegionChoice::lowestHighFret() const
{
    return lowFret() + guitar::kMinRegionFrets - 1;
}

bool FretRegionChoice::isWholeRange() const
{
    return lowFret() == 0 && highFret() == guitar::kFretLimit;
}

void FretRegionChoice::edited() const
{
    if (onChange)
    {
        onChange(isWholeRange() ? std::nullopt
                                : std::optional(guitar::FretRegion{.low = lowFret(), .high = highFret()}));
    }
}

juce::Point<std::int32_t> FretRegionChoice::preferredSize() const
{
    return {Metrics::kFretSliderWidth + 2 * (Metrics::kGap + widthForFont(*this, Metrics::kFretFieldWidth)),
            Metrics::kControlHeight};
}

void FretRegionChoice::resized()
{
    auto area = getLocalBounds();
    const std::int32_t fieldWidth = widthForFont(*this, Metrics::kFretFieldWidth);
    lowField_.setBounds(area.removeFromLeft(fieldWidth));
    highField_.setBounds(area.removeFromRight(fieldWidth));
    range_.setBounds(area.reduced(Metrics::kGap, 0));
}

void FretRegionChoice::lookAndFeelChanged()
{
    for (auto* field : {&lowField_, &highField_})
    {
        field->setFont(textFont(*this));
    }
    resized();
}

} // namespace guitarcomposer::plugin
