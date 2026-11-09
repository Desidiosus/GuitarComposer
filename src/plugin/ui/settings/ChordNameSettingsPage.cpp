// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/ChordNameSettingsPage.h"

namespace guitarcomposer::plugin
{

ChordNameSettingsPage::ChordNameSettingsPage(SharedUserSettings& settings) : SettingsPage(settings)
{
    addGroup("Chords");
    addRow("Symbol style", symbolStyle_, "How chord names are written.",
           [](auto& stored) -> auto& { return stored.chordNames.symbolStyle; });
    addGroup("Notes");
    addRow("Spelling", spelling_, "Whether notes are written with sharps or flats.",
           [](auto& stored) -> auto& { return stored.chordNames.spelling; });
    addGroup("Roman numerals");
    addRow("Count from", numerals_,
           Hint{.label = "Roman numerals", .text = "Which scale the Roman numerals are counted from."},
           [](auto& stored) -> auto& { return stored.chordNames.numeralReference; });
    addRow("Secondary numerals (V7/V)", secondaryNumerals_,
           Hint{.label = "Secondary numerals", .text = "Write chords like D7 in C major as V7/V."},
           [](auto& stored) -> auto& { return stored.chordNames.secondaryNumerals; });
}

} // namespace guitarcomposer::plugin
