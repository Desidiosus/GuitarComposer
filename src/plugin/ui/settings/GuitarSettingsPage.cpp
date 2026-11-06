// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/GuitarSettingsPage.h"

#include <tuple>

namespace guitarcomposer::plugin
{

GuitarSettingsPage::GuitarSettingsPage(SharedUserSettings& settings) : settings_(settings)
{
    leftHanded_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.leftHanded; });
    highestFret_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.highestFret; });
    neckFrets_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.fretboard.frets; });
    fretSpacing_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.fretboard.spacing; });
    capoLook_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.fretboard.capo; });
    shapeStyle_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.preferences.style; });
    fretRegion_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.preferences.region; });
    difficulty_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.preferences.difficulties; });
    partialShapes_.onChange =
        settings_.setterFor([](UserSettings& stored) -> auto& { return stored.hand.preferences.partialShapes; });

    addGroup("Hand");
    addRow(leftHandedRow_);
    addRow(highestFretRow_);
    addRow(neckFretsRow_);
    addRow(fretSpacingRow_);
    addRow(capoLookRow_);
    addGroup("Shapes");
    addRow(shapeStyleRow_);
    addRow(fretRegionRow_);
    addRow(difficultyRow_);
    addRow(partialShapesRow_);
}

void GuitarSettingsPage::refresh()
{
    const auto [hand, leftHanded, fretboard] = settings_.read(
        [](const UserSettings& stored) { return std::tuple(stored.hand, stored.leftHanded, stored.fretboard); });
    leftHanded_.setOn(leftHanded);
    highestFret_.setValue(hand.highestFret);
    neckFrets_.setValue(fretboard.frets);
    fretSpacing_.setSelected(fretboard.spacing);
    capoLook_.setSelected(fretboard.capo);
    const auto& [style, region, difficulties, partial] = hand.preferences;
    shapeStyle_.setSelected(style);
    fretRegion_.setRegion(region);
    difficulty_.setChosen(difficulties);
    partialShapes_.setOn(partial);
}

} // namespace guitarcomposer::plugin
