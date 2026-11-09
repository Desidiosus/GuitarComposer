// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/ValueChoice.h"
#include "plugin/ui/settings/SettingsPage.h"

namespace guitarcomposer::plugin
{

class ChordNameSettingsPage final : public SettingsPage
{
  public:
    explicit ChordNameSettingsPage(SharedUserSettings& settings);

  private:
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
};

} // namespace guitarcomposer::plugin
