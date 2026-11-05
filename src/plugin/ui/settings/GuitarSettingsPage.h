// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Tuning.h"
#include "plugin/SharedUserSettings.h"
#include "plugin/ui/components/DifficultyChips.h"
#include "plugin/ui/components/FretRegionChoice.h"
#include "plugin/ui/components/NumberStepper.h"
#include "plugin/ui/components/SegmentedChoice.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/settings/SettingsPage.h"

namespace guitarcomposer::plugin
{

class GuitarSettingsPage final : public SettingsPage
{
  public:
    explicit GuitarSettingsPage(SharedUserSettings& settings);

    void refresh();

  private:
    SharedUserSettings& settings_;
    Switch leftHanded_;
    NumberStepper highestFret_{1, guitar::kFretLimit};
    ValueChoice<guitar::ShapeStyle> shapeStyle_{{{.value = guitar::ShapeStyle::Either, .option = {"No preference"}},
                                                 {.value = guitar::ShapeStyle::Open, .option = {"Open"}},
                                                 {.value = guitar::ShapeStyle::Barre, .option = {"Barre"}}}};
    FretRegionChoice fretRegion_;
    DifficultyChips difficulty_;
    Switch partialShapes_;
    SettingRow leftHandedRow_{"Left-handed", leftHanded_,
                              "Flip fretboard and chord diagrams for a left-handed guitar."};
    SettingRow highestFretRow_{"Highest fret", highestFret_, "Shapes never go above this fret."};
    SettingRow shapeStyleRow_{"Shape style", shapeStyle_, "Prefer open chords, barre chords, or either."};
    SettingRow fretRegionRow_{"Fret region", fretRegion_, "Prefer shapes between these frets."};
    SettingRow difficultyRow_{"Difficulty", difficulty_, "Which shape difficulties to suggest."};
    SettingRow partialShapesRow_{"Partial shapes", partialShapes_, "Allow shapes that sound on only three strings."};
};

} // namespace guitarcomposer::plugin
