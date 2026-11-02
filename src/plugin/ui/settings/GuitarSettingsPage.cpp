// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/GuitarSettingsPage.h"

namespace guitarcomposer::plugin
{

GuitarSettingsPage::GuitarSettingsPage(SharedUserSettings& settings) : settings_(settings)
{
    leftHanded_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.leftHanded; });
    highestFret_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.highestFret; });
    shapeStyle_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.preferences.style; });
    fretRegion_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.preferences.region; });
    difficulty_.onChange = settings_.setterFor([](UserSettings& stored) -> auto&
                                               { return stored.hand.preferences.difficulties; });
    partialShapes_.onChange = settings_.setterFor([](UserSettings& stored) -> auto&
                                                  { return stored.hand.preferences.partialShapes; });

    addGroup("Hand");
    addRow(leftHandedRow_);
    addRow(highestFretRow_);
    addGroup("Shapes");
    addRow(shapeStyleRow_);
    addRow(fretRegionRow_);
    addRow(difficultyRow_);
    addRow(partialShapesRow_);
}

void GuitarSettingsPage::refresh()
{
    const auto [hand, leftHanded] =
        settings_.read([](const UserSettings& stored) { return std::pair(stored.hand, stored.leftHanded); });
    leftHanded_.setOn(leftHanded);
    highestFret_.setValue(hand.highestFret);
    const auto& [style, region, difficulties, partial] = hand.preferences;
    shapeStyle_.setSelected(style);
    fretRegion_.setRegion(region);
    difficulty_.setChosen(difficulties);
    partialShapes_.setOn(partial);
}

} // namespace guitarcomposer::plugin
