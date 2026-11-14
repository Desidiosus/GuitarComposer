// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"
#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/components/DifficultyChips.h"
#include "plugin/ui/components/FretRegionChoice.h"
#include "plugin/ui/components/NumberStepper.h"
#include "plugin/ui/components/SwatchMenu.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/ValueChoice.h"
#include "plugin/ui/settings/SettingsPage.h"

namespace guitarcomposer::plugin
{

class GuitarSettingsPage final : public SettingsPage
{
  public:
    explicit GuitarSettingsPage(SharedUserSettings& settings);

  private:
    Switch leftHanded_;
    NumberStepper highestFret_{1, guitar::kFretLimit};
    NumberStepper neckFrets_{kMinNeckFrets, guitar::kFretLimit};
    ValueChoice<FretSpacing> fretSpacing_{{{.value = FretSpacing::Realistic, .option = {"Realistic"}},
                                           {.value = FretSpacing::Gentle, .option = {"Gentle"}},
                                           {.value = FretSpacing::Even, .option = {"Even"}}}};
    ValueChoice<CapoLook> capoLook_{
        {{.value = CapoLook::Nut, .option = {"Nut"}}, {.value = CapoLook::Bar, .option = {"Bar on the neck"}}}};
    ValueChoice<FretboardColour, SwatchMenu> fretboardColour_;
    ValueChoice<guitar::ShapeStyle> shapeStyle_{{{.value = guitar::ShapeStyle::Either, .option = {"No preference"}},
                                                 {.value = guitar::ShapeStyle::Open, .option = {"Open"}},
                                                 {.value = guitar::ShapeStyle::Barre, .option = {"Barre"}}}};
    FretRegionChoice fretRegion_;
    DifficultyChips difficulty_;
    Switch partialShapes_;
};

} // namespace guitarcomposer::plugin
