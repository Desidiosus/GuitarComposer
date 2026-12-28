// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/FretRangeChoice.h"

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

constexpr std::int32_t kMinThumb = 1;

} // namespace

FretRangeChoice::FretRangeChoice()
{
    range_.setRange(0, guitar::kFretLimit, 1);
    range_.onValueChange = [this]
    {
        keepMinimumSize();
        showFrets();
    };
    range_.onDragEnd = [this] { report(); };
    addAndMakeVisible(range_);
    setUpField(lowField_, [this](const std::int32_t fret)
               { range_.setMinValue(std::clamp(fret, 0, highestLowFret()), juce::dontSendNotification); });
    setUpField(
        highField_, [this](const std::int32_t fret)
        { range_.setMaxValue(std::clamp(fret, lowestHighFret(), guitar::kFretLimit), juce::dontSendNotification); });
    setValue(std::nullopt);
    showFrets();
}

void FretRangeChoice::setUpField(NumberField& field, std::function<void(std::int32_t)> setThumbFret)
{
    field.onWheelStep = [this, &field, setThumbFret](const std::int32_t change)
    { changeFret(field.number() + change, setThumbFret); };
    field.onNumberChange = [this, setThumbFret = std::move(setThumbFret)](const std::int32_t fret)
    { changeFret(fret, setThumbFret); };
    addAndMakeVisible(field);
}

void FretRangeChoice::changeFret(const std::int32_t fret, const std::function<void(std::int32_t)>& setThumbFret)
{
    const std::int32_t low = lowFret();
    const std::int32_t high = highFret();
    setThumbFret(fret);
    showFrets();
    if (low != lowFret() || high != highFret())
    {
        report();
    }
}

void FretRangeChoice::keepMinimumSize()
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

void FretRangeChoice::showFrets()
{
    lowField_.setNumber(lowFret());
    highField_.setNumber(highFret());
}

void FretRangeChoice::setValue(const std::optional<guitar::FretRange>& fretRange)
{
    const auto [low, high] = fretRange.value_or(guitar::FretRange{.low = 0, .high = guitar::kFretLimit});
    if (low == lowFret() && high == highFret())
    {
        return;
    }
    range_.setMinAndMaxValues(low, high, juce::dontSendNotification);
    showFrets();
}

std::int32_t FretRangeChoice::lowFret() const
{
    return juce::roundToInt(range_.getMinValue());
}

std::int32_t FretRangeChoice::highFret() const
{
    return juce::roundToInt(range_.getMaxValue());
}

std::int32_t FretRangeChoice::highestLowFret() const
{
    return highFret() - guitar::kMinFretRangeSize + 1;
}

std::int32_t FretRangeChoice::lowestHighFret() const
{
    return lowFret() + guitar::kMinFretRangeSize - 1;
}

bool FretRangeChoice::isWholeRange() const
{
    return lowFret() == 0 && highFret() == guitar::kFretLimit;
}

void FretRangeChoice::report() const
{
    if (onChange)
    {
        onChange(isWholeRange() ? std::nullopt
                                : std::optional(guitar::FretRange{.low = lowFret(), .high = highFret()}));
    }
}

juce::Point<std::int32_t> FretRangeChoice::preferredSize() const
{
    return {scaledToFont(*this, Metrics::kFretSliderWidth) +
                2 * (Metrics::kGap + scaledToFont(*this, Metrics::kNumberFieldWidth)),
            scaledToFont(*this, Metrics::kControlHeight)};
}

void FretRangeChoice::resized()
{
    auto area = getLocalBounds();
    const std::int32_t fieldWidth = scaledToFont(*this, Metrics::kNumberFieldWidth);
    lowField_.setBounds(area.removeFromLeft(fieldWidth));
    highField_.setBounds(area.removeFromRight(fieldWidth));
    range_.setBounds(area.reduced(Metrics::kGap - Metrics::kFocusRingOutset, 0));
}

} // namespace guitarcomposer::plugin
