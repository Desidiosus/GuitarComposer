// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/PreferencesBar.h"

#include "plugin/lab/LabTab.h"

#include <initializer_list>

namespace guitarcomposer::plugin
{
namespace
{

void fill(juce::ComboBox& box, const std::initializer_list<const char*> items, const juce::String& tooltip)
{
    int id = 1;
    for (const auto* item : items)
    {
        box.addItem(juce::String::fromUTF8(item), id++);
    }
    box.setTooltip(tooltip);
}

template <typename Enum> Enum selected(const juce::ComboBox& box, const Enum fallback)
{
    const auto index = selectedIndex(box);
    return index ? static_cast<Enum>(*index) : fallback;
}

template <typename Enum> void select(juce::ComboBox& box, Enum value)
{
    box.setSelectedId(static_cast<int>(value) + 1, juce::dontSendNotification);
}

} // namespace

PreferencesBar::PreferencesBar(std::function<void(const theory::DisplayOptions&)> onChange)
    : changed_(std::move(onChange))
{
    fill(symbolStyle_, {"Pop symbols", "Jazz symbols", "Long names", "Harte"}, "Chord symbol style");
    fill(accidentals_, {"b #", "♭ ♯"}, "Accidentals");
    fill(spelling_, {"Scale-aware spelling", "Sharps", "Flats"}, "Note spelling");
    fill(octaves_, {"Middle C = C4", "Middle C = C3"}, "Octave naming");
    fill(numeralReference_, {"Numerals from major", "Numerals from scale"}, "Roman numeral reference");
    fill(inversionStyle_, {"Figured bass", "Slash degrees"}, "Roman numeral inversions");

    for (auto* box :
         {&symbolStyle_, &accidentals_, &spelling_, &octaves_, &numeralReference_, &inversionStyle_})
    {
        box->onChange = [this] { changed_(collect()); };
        addAndMakeVisible(box);
    }
    slashBass_.onClick = [this] { changed_(collect()); };
    addAndMakeVisible(slashBass_);

    setOptions({});
}

void PreferencesBar::setOptions(const theory::DisplayOptions& options)
{
    select(symbolStyle_, options.symbolStyle);
    select(accidentals_, options.accidentals);
    select(spelling_, options.spelling);
    select(octaves_, options.octaves);
    select(numeralReference_, options.numeralReference);
    select(inversionStyle_, options.inversionStyle);
    slashBass_.setToggleState(options.showSlashBass, juce::dontSendNotification);
}

theory::DisplayOptions PreferencesBar::collect() const
{
    theory::DisplayOptions options;
    options.symbolStyle = selected(symbolStyle_, options.symbolStyle);
    options.accidentals = selected(accidentals_, options.accidentals);
    options.spelling = selected(spelling_, options.spelling);
    options.octaves = selected(octaves_, options.octaves);
    options.numeralReference = selected(numeralReference_, options.numeralReference);
    options.inversionStyle = selected(inversionStyle_, options.inversionStyle);
    options.showSlashBass = slashBass_.getToggleState();
    return options;
}

void PreferencesBar::resized()
{
    auto area = getLocalBounds();
    const int width = area.getWidth() / 7;
    for (auto* component : std::initializer_list<Component*>{&symbolStyle_, &accidentals_, &spelling_,
                                                             &octaves_, &numeralReference_, &inversionStyle_})
    {
        component->setBounds(area.removeFromLeft(width).reduced(2, 0));
    }
    slashBass_.setBounds(area.reduced(2, 0));
}

} // namespace guitarcomposer::plugin
