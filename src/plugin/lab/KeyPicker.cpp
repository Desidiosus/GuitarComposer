// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/KeyPicker.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"
#include "plugin/lab/LabTab.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

KeyPicker::KeyPicker(const theory::Catalogue& scaleCatalogue) : catalogue_(scaleCatalogue)
{
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        tonic_.addItem(tonicName(pitchClass, theory::Accidentals::Ascii), pitchClass + 1);
    }

    for (std::size_t index = 0; index < catalogue_.scales().size(); ++index)
    {
        scale_.addItem(juce::String(catalogue_.scales()[index].name), static_cast<std::int32_t>(index) + 1);
    }

    tonic_.setSelectedId(1, juce::dontSendNotification);
    scale_.setSelectedId(1, juce::dontSendNotification);
    tonic_.onChange = [this]
    {
        if (onChange)
        {
            onChange();
        }
    };
    scale_.onChange = tonic_.onChange;

    addAndMakeVisible(tonic_);
    addAndMakeVisible(scale_);
}

const theory::ScaleType& KeyPicker::selectedType() const
{
    return catalogue_.scales()[static_cast<std::size_t>(selectedIndex(scale_).value_or(0))];
}

theory::Scale KeyPicker::key() const
{
    const auto& type = selectedType();
    return {theory::tonicSpelling(tonicPitchClass(), type), type};
}

std::int32_t KeyPicker::tonicPitchClass() const
{
    return selectedIndex(tonic_).value_or(0);
}

std::string KeyPicker::scaleId() const
{
    return selectedType().id;
}

void KeyPicker::select(const std::int32_t pitchClass, const std::string& scaleId)
{
    tonic_.setSelectedItemIndex(pitchClass, juce::dontSendNotification);
    for (std::size_t index = 0; index < catalogue_.scales().size(); ++index)
    {
        if (catalogue_.scales()[index].id == scaleId)
        {
            scale_.setSelectedId(static_cast<std::int32_t>(index) + 1, juce::dontSendNotification);
        }
    }
}

void KeyPicker::showAccidentals(const theory::Accidentals accidentals)
{
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        tonic_.changeItemText(pitchClass + 1, tonicName(pitchClass, accidentals));
    }
}

void KeyPicker::resized()
{
    auto area = getLocalBounds();
    tonic_.setBounds(area.removeFromLeft(110));
    area.removeFromLeft(8);
    scale_.setBounds(area.removeFromLeft(260));
}

} // namespace guitarcomposer::plugin
