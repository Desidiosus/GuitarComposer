// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabSettingsBar.h"

#include <initializer_list>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

template <typename Enum>
void fill(juce::ComboBox& box, const std::initializer_list<std::pair<Enum, const char*>> items,
          const juce::String& tooltip)
{
    for (const auto& [value, item] : items)
    {
        box.addItem(juce::String::fromUTF8(item), static_cast<int>(value) + 1);
    }
    box.setTooltip(tooltip);
}

template <typename Enum> Enum selected(const juce::ComboBox& box, const Enum fallback)
{
    const int id = box.getSelectedId();
    return id > 0 ? static_cast<Enum>(id - 1) : fallback;
}

template <typename Enum> void select(juce::ComboBox& box, Enum value)
{
    box.setSelectedId(static_cast<int>(value) + 1, juce::dontSendNotification);
}

} // namespace

LabSettingsBar::LabSettingsBar(Change onChange) : changed_(std::move(onChange))
{
    using theory::NumeralReference;
    using theory::SpellingPolicy;
    using theory::SymbolStyle;
    fill<SymbolStyle>(symbolStyle_,
                      {{SymbolStyle::Pop, "Pop symbols"},
                       {SymbolStyle::Jazz, "Jazz symbols"},
                       {SymbolStyle::Harte, "Harte"}},
                      "Chord symbol style");
    fill<SpellingPolicy>(spelling_,
                         {{SpellingPolicy::ScaleAware, "Scale-aware spelling"},
                          {SpellingPolicy::Sharps, "Sharps"},
                          {SpellingPolicy::Flats, "Flats"}},
                         "Note spelling");
    fill<NumeralReference>(numeralReference_,
                           {{NumeralReference::MajorOfTonic, "Numerals from major"},
                            {NumeralReference::CurrentScale, "Numerals from scale"}},
                           "Roman numeral reference");

    for (auto* box : {&symbolStyle_, &spelling_, &numeralReference_})
    {
        box->onChange = [this] { publish(); };
        addAndMakeVisible(box);
    }
    secondaryNumerals_.setTooltip("Write chords like D7 in C major as V7/V");
    secondaryNumerals_.onClick = [this] { publish(); };
    addAndMakeVisible(secondaryNumerals_);

    setNames({});
}

void LabSettingsBar::setNames(const ChordNameSettings& names)
{
    shownNames_ = names;
    select(symbolStyle_, names.symbolStyle);
    select(spelling_, names.spelling);
    select(numeralReference_, names.numeralReference);
    secondaryNumerals_.setToggleState(names.secondaryNumerals, juce::dontSendNotification);
}

ChordNameSettings LabSettingsBar::collect() const
{
    ChordNameSettings names;
    names.symbolStyle = selected(symbolStyle_, names.symbolStyle);
    names.spelling = selected(spelling_, names.spelling);
    names.numeralReference = selected(numeralReference_, names.numeralReference);
    names.secondaryNumerals = secondaryNumerals_.getToggleState();
    return names;
}

void LabSettingsBar::publish()
{
    const auto edited = collect();
    changed_(shownNames_, edited);
    shownNames_ = edited;
}

void LabSettingsBar::resized()
{
    auto area = getLocalBounds();
    const std::initializer_list<Component*> columns{&symbolStyle_, &spelling_, &numeralReference_,
                                                    &secondaryNumerals_};
    const int width = area.getWidth() / static_cast<int>(columns.size());
    for (auto* component : columns)
    {
        component->setBounds(area.removeFromLeft(width).reduced(2, 0));
    }
}

} // namespace guitarcomposer::plugin
