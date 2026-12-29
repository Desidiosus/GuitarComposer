// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/DetectionMode.h"
#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/settings/WindowSizing.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{

struct ChordNameSettings
{
    theory::SymbolStyle symbolStyle = theory::DisplayOptions{}.symbolStyle;
    bool secondaryNumerals = theory::DisplayOptions{}.secondaryNumerals;

    bool operator==(const ChordNameSettings&) const = default;
};

struct HandSettings
{
    std::int32_t highestFret = guitar::Profile{}.highestFret;
    guitar::ShapePreferences preferences = {};

    bool operator==(const HandSettings&) const = default;
};

enum class FretSpacing : std::uint8_t
{
    Realistic,
    Gentle,
    Even
};

enum class CapoLook : std::uint8_t
{
    Nut,
    Bar
};

enum class FretboardColour : std::uint8_t
{
    Gold,
    Mint,
    Blue,
    Violet,
    Rose
};

inline constexpr std::size_t kFretboardColourCount = std::to_underlying(FretboardColour::Rose) + 1;

inline constexpr std::int32_t kMinNeckFrets = 18;
inline constexpr std::int32_t kDefaultNeckFrets = 22;

struct FretboardSettings
{
    FretSpacing spacing = FretSpacing::Gentle;
    CapoLook capo = CapoLook::Nut;
    std::int32_t frets = kDefaultNeckFrets;
    FretboardColour colour = FretboardColour::Gold;

    bool operator==(const FretboardSettings&) const = default;
};

enum class GridStep : std::uint8_t
{
    Quarter,
    Eighth,
    Sixteenth
};

double gridStepBeats(GridStep step);

struct ChordRowSettings
{
    GridStep grid = GridStep::Eighth;

    bool operator==(const ChordRowSettings&) const = default;
};

struct RecordingSettings
{
    analysis::DetectionMode detectionMode = analysis::DetectionMode::Simple;
    bool playAsGuitarChords = true;

    bool operator==(const RecordingSettings&) const = default;
};

enum class ColourTheme : std::uint8_t
{
    Dark,
    Light
};

inline constexpr std::array kFontPercents{90, 100, 110, 125, 150};
inline constexpr std::int32_t kWholePercent = 100;

struct WindowSettings
{
    WindowSize size = kDefaultWindowSize;
    std::int32_t fontPercent = kWholePercent;
    ColourTheme theme = ColourTheme::Dark;
    bool statusBar = true;

    bool operator==(const WindowSettings&) const = default;
};

struct UserSettings
{
    ChordNameSettings chordNames;
    bool leftHanded = false;
    FretboardSettings fretboard;
    ChordRowSettings chordRow;
    RecordingSettings recording;
    HandSettings hand;
    WindowSettings window;
    guitar::KnownShapes knownShapes;

    bool operator==(const UserSettings&) const = default;
};

inline constexpr std::int32_t kUserSettingsVersion = 2;

std::string toJson(const UserSettings& settings, std::string_view previousText = {});

std::optional<UserSettings> userSettingsFromJson(std::string_view text);

theory::DisplayOptions displayOptionsOf(const ChordNameSettings& names);

guitar::Profile withHand(guitar::Profile profile, const HandSettings& hand);

void setShapeKnown(UserSettings& settings, const guitar::ShapeId& id, bool known);

} // namespace guitarcomposer::plugin
