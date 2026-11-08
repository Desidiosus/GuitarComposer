// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"
#include "plugin/settings/SharedUserSettings.h"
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
    NumberStepper neckFrets_{kMinNeckFrets, guitar::kFretLimit};
    ValueChoice<FretSpacing> fretSpacing_{{{.value = FretSpacing::Realistic, .option = {"Realistic"}},
                                           {.value = FretSpacing::Gentle, .option = {"Gentle"}},
                                           {.value = FretSpacing::Even, .option = {"Even"}}}};
    ValueChoice<CapoLook> capoLook_{
        {{.value = CapoLook::Nut, .option = {"Nut"}}, {.value = CapoLook::Bar, .option = {"Bar on the neck"}}}};
    ValueChoice<guitar::ShapeStyle> shapeStyle_{{{.value = guitar::ShapeStyle::Either, .option = {"No preference"}},
                                                 {.value = guitar::ShapeStyle::Open, .option = {"Open"}},
                                                 {.value = guitar::ShapeStyle::Barre, .option = {"Barre"}}}};
    FretRegionChoice fretRegion_;
    DifficultyChips difficulty_;
    Switch partialShapes_;
    SettingRow leftHandedRow_{"Left-handed", leftHanded_,
                              "Flip fretboard and chord diagrams for a left-handed guitar."};
    SettingRow highestFretRow_{"Highest fret", highestFret_, "Shapes never go above this fret."};
    SettingRow neckFretsRow_{"Frets on the neck", neckFrets_, "How many frets the fretboard shows."};
    SettingRow fretSpacingRow_{"Fret spacing", fretSpacing_,
                               "How fret widths shrink up the neck, like a real guitar or all the same."};
    SettingRow capoLookRow_{"Capo shown as", capoLook_, "Show the capo as the nut, or as a bar on the full neck."};
    SettingRow shapeStyleRow_{"Shape style", shapeStyle_, "Prefer open chords, barre chords, or either."};
    SettingRow fretRegionRow_{"Fret region", fretRegion_, "Prefer shapes between these frets."};
    SettingRow difficultyRow_{"Difficulty", difficulty_, "Which shape difficulties to suggest."};
    SettingRow partialShapesRow_{"Partial shapes", partialShapes_, "Allow shapes that sound on only three strings."};
};

} // namespace guitarcomposer::plugin
