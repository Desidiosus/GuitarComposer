// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/ChordNameSettingsPage.h"

namespace guitarcomposer::plugin
{

ChordNameSettingsPage::ChordNameSettingsPage(SharedUserSettings& settings) : settings_(settings)
{
    symbolStyle_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.chordNames.symbolStyle; });
    spelling_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.chordNames.spelling; });
    numerals_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.chordNames.numeralReference; });
    secondaryNumerals_.onChange = settings_.setterFor([](UserSettings& stored) -> auto&
                                                      { return stored.chordNames.secondaryNumerals; });

    addGroup("Chords");
    addRow(symbolStyleRow_);
    addGroup("Notes");
    addRow(spellingRow_);
    addGroup("Roman numerals");
    addRow(numeralsRow_);
    addRow(secondaryNumeralsRow_);
}

void ChordNameSettingsPage::refresh()
{
    // ReSharper disable once CppUseStructuredBinding
    const auto names = settings_.read([](const UserSettings& stored) { return stored.chordNames; });
    symbolStyle_.setSelected(names.symbolStyle);
    spelling_.setSelected(names.spelling);
    numerals_.setSelected(names.numeralReference);
    secondaryNumerals_.setOn(names.secondaryNumerals);
}

} // namespace guitarcomposer::plugin
