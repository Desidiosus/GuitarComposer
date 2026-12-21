// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/StepperField.h"

#include "BinaryData.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

StepperField::StepperField(const juce::String& itemName, Callbacks callbacks, const Hints& hints)
    : onStep_(std::move(callbacks.onStep)), textLink_([this] { return textLook(); }, std::move(callbacks.onTextClick)),
      previous_("Previous " + itemName, iconPath(BinaryData::chevron_left_svg, BinaryData::chevron_left_svgSize),
                kLargeIconSmallButtonStyle),
      next_("Next " + itemName, iconPath(BinaryData::chevron_right_svg, BinaryData::chevron_right_svgSize),
            kLargeIconSmallButtonStyle)
{
    previous_.onClick = [this] { onStep_(-1); };
    next_.onClick = [this] { onStep_(1); };
    setHint(textLink_, hints.text);
    setHint(previous_, hints.previous);
    setHint(next_, hints.next);
    addAndMakeVisible(previous_);
    addAndMakeVisible(textLink_);
    addAndMakeVisible(next_);
}

void StepperField::setText(const juce::String& text)
{
    if (std::exchange(text_, text) != text)
    {
        textLink_.repaint();
    }
}

void StepperField::setSteppingEnabled(const bool enabled)
{
    previous_.setEnabled(enabled);
    next_.setEnabled(enabled);
}

LinkLook StepperField::textLook() const
{
    return {.font = textFont(*this),
            .text = text_,
            .colour = paletteOf(*this).text,
            .justification = juce::Justification::centred};
}

void StepperField::paint(juce::Graphics& g)
{
    fieldLookOf(*this).paintSunkenArea(g, getLocalBounds().toFloat());
}

void StepperField::resized()
{
    auto area = getLocalBounds();
    const auto buttonSize = scaledToFont(*this, Metrics::kSmallButtonSize);
    previous_.setBounds(area.removeFromLeft(buttonSize).withSizeKeepingCentre(buttonSize, buttonSize));
    next_.setBounds(area.removeFromRight(buttonSize).withSizeKeepingCentre(buttonSize, buttonSize));
    textLink_.setBounds(FieldLook::sunkenArea(area.toFloat()).toNearestInt());
}

} // namespace guitarcomposer::plugin
