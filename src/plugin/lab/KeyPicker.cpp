// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/KeyPicker.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"
#include "plugin/lab/LabTab.h"

namespace guitarcomposer::plugin
{

KeyPicker::KeyPicker(const theory::LoadedCatalogue& scaleCatalogue) : catalogue_(scaleCatalogue)
{
    const juce::StringArray tonics{"C",     "C#/Db", "D",     "Eb/D#", "E",     "F",
                                   "F#/Gb", "G",     "Ab/G#", "A",     "Bb/A#", "B"};
    for (int pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        tonic_.addItem(tonics[pitchClass], pitchClass + 1);
    }

    if (catalogue_)
    {
        for (std::size_t index = 0; index < catalogue_->scales().size(); ++index)
        {
            scale_.addItem(juce::String(catalogue_->scales()[index].name), static_cast<int>(index) + 1);
        }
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

const theory::ScaleType* KeyPicker::selectedType() const
{
    const auto index = selectedIndex(scale_);
    if (!catalogue_ || !index)
    {
        return nullptr;
    }
    return &catalogue_->scales()[static_cast<std::size_t>(*index)];
}

std::optional<theory::Scale> KeyPicker::key() const
{
    const auto* type = selectedType();
    if (type == nullptr)
    {
        return std::nullopt;
    }
    return theory::Scale(theory::tonicSpelling(tonicPitchClass(), *type), *type);
}

int KeyPicker::tonicPitchClass() const
{
    return selectedIndex(tonic_).value_or(0);
}

std::string KeyPicker::scaleId() const
{
    const auto* type = selectedType();
    return type == nullptr ? std::string() : type->id;
}

void KeyPicker::select(const int pitchClass, const std::string& scaleId)
{
    tonic_.setSelectedItemIndex(pitchClass, juce::dontSendNotification);
    if (!catalogue_)
    {
        return;
    }
    for (std::size_t index = 0; index < catalogue_->scales().size(); ++index)
    {
        if (catalogue_->scales()[index].id == scaleId)
        {
            scale_.setSelectedId(static_cast<int>(index) + 1, juce::dontSendNotification);
        }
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
