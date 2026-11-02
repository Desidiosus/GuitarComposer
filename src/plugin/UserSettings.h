// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/WindowSizing.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

struct ChordNameSettings
{
    theory::SymbolStyle symbolStyle = theory::DisplayOptions{}.symbolStyle;
    theory::SpellingPolicy spelling = theory::DisplayOptions{}.spelling;
    theory::NumeralReference numeralReference = theory::DisplayOptions{}.numeralReference;
    bool secondaryNumerals = theory::DisplayOptions{}.secondaryNumerals;

    bool operator==(const ChordNameSettings&) const = default;
};

struct HandSettings
{
    int highestFret = guitar::Profile{}.highestFret;
    int maxSpan = guitar::Profile{}.maxSpan;
    int maxFingers = guitar::Profile{}.maxFingers;
    guitar::ShapePreferences preferences;

    bool operator==(const HandSettings&) const = default;
};

enum class ColourTheme : std::uint8_t
{
    Dark,
    Light
};

inline constexpr std::array kFontPercents{90, 100, 110, 125, 150};
inline constexpr int kWholePercent = 100;

struct WindowSettings
{
    WindowSize size = kMinimumWindowSize;
    int fontPercent = kWholePercent;
    ColourTheme theme = ColourTheme::Dark;
    bool statusBar = true;

    bool operator==(const WindowSettings&) const = default;
};

struct UserSettings
{
    ChordNameSettings chordNames;
    bool leftHanded = false;
    HandSettings hand;
    WindowSettings window;
    guitar::KnownShapes knownShapes;

    bool operator==(const UserSettings&) const = default;
};

inline constexpr int kUserSettingsVersion = 2;

std::string toJson(const UserSettings& settings, std::string_view previousText = {});

std::optional<UserSettings> userSettingsFromJson(std::string_view text);

theory::DisplayOptions displayOptionsOf(const ChordNameSettings& names);

HandSettings handOf(const guitar::Profile& profile);
guitar::Profile withHand(guitar::Profile profile, const HandSettings& hand);

void applyChanges(HandSettings& settings, const HandSettings& before, const HandSettings& after);
void applyChanges(ChordNameSettings& settings, const ChordNameSettings& before,
                  const ChordNameSettings& after);

} // namespace guitarcomposer::plugin
