// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/theory/DisplayOptions.h"

#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

struct HandSettings
{
    int highestFret = guitar::Profile{}.highestFret;
    int maxSpan = guitar::Profile{}.maxSpan;
    int maxFingers = guitar::Profile{}.maxFingers;
    guitar::ShapePreferences preferences;

    bool operator==(const HandSettings&) const = default;
};

struct UserSettings
{
    theory::DisplayOptions display;
    bool leftHanded = false;
    HandSettings hand;
    guitar::KnownShapes knownShapes;

    bool operator==(const UserSettings&) const = default;
};

inline constexpr int kUserSettingsVersion = 1;

std::string toJson(const UserSettings& settings, std::string_view previousText = {});

std::optional<UserSettings> userSettingsFromJson(std::string_view text);

HandSettings handOf(const guitar::Profile& profile);
guitar::Profile withHand(guitar::Profile profile, const HandSettings& hand);
std::optional<HandSettings> changedHand(const guitar::Profile& before, const guitar::Profile& after);

void applyChanges(HandSettings& settings, const HandSettings& before, const HandSettings& after);
void applyChanges(theory::DisplayOptions& settings, const theory::DisplayOptions& before,
                  const theory::DisplayOptions& after);

} // namespace guitarcomposer::plugin
