// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/components/SegmentedChoice.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/settings/SettingsPage.h"

namespace guitarcomposer::plugin
{

class ChordNameSettingsPage final : public SettingsPage
{
  public:
    explicit ChordNameSettingsPage(SharedUserSettings& settings);

    void refresh();

  private:
    SharedUserSettings& settings_;
    ValueChoice<theory::SymbolStyle> symbolStyle_{
        {{.value = theory::SymbolStyle::Pop, .option = {"Pop", juce::String::fromUTF8("Cmaj7 · Cm7♭5")}},
         {.value = theory::SymbolStyle::Jazz, .option = {"Jazz", juce::String::fromUTF8("CΔ7 · Cø7")}},
         {.value = theory::SymbolStyle::Harte, .option = {"Harte", juce::String::fromUTF8("C:maj7 · C:hdim7")}}}};
    ValueChoice<theory::SpellingPolicy> spelling_{
        {{.value = theory::SpellingPolicy::ScaleAware, .option = {"Follow the scale"}},
         {.value = theory::SpellingPolicy::Sharps, .option = {"Sharps"}},
         {.value = theory::SpellingPolicy::Flats, .option = {"Flats"}}}};
    ValueChoice<theory::NumeralReference> numerals_{
        {{.value = theory::NumeralReference::CurrentScale, .option = {"The current scale"}},
         {.value = theory::NumeralReference::MajorOfTonic, .option = {"The major scale"}}}};
    Switch secondaryNumerals_;
    SettingRow symbolStyleRow_{"Symbol style", symbolStyle_, "How chord names are written."};
    SettingRow spellingRow_{"Spelling", spelling_, "Whether notes are written with sharps or flats."};
    SettingRow numeralsRow_{"Count from",
                            numerals_,
                            {.label = "Roman numerals", .text = "Which scale the Roman numerals are counted from."}};
    SettingRow secondaryNumeralsRow_{
        "Secondary numerals (V7/V)",
        secondaryNumerals_,
        {.label = "Secondary numerals", .text = "Write chords like D7 in C major as V7/V."}};
};

} // namespace guitarcomposer::plugin
