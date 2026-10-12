// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Tuning.h"

#include <cstdint>
#include <optional>

namespace guitarcomposer::guitar
{

inline constexpr int kMinSpan = 2;
inline constexpr int kMaxSpan = 7;
inline constexpr int kHandFingers = 4;
inline constexpr int kDefaultHighestFret = 12;
inline constexpr int kMinSoundingStrings = 3;
inline constexpr int kUnplayedStringsAllowed = 2;

enum class ShapeStyle : std::uint8_t
{
    Either,
    Open,
    Barre
};

enum class Difficulty : std::uint8_t
{
    Easy,
    Medium,
    Hard,
    VeryHard
};

struct FretRegion
{
    int low = 0;
    int high = kDefaultHighestFret;

    bool operator==(const FretRegion&) const = default;
};

struct ShapePreferences
{
    ShapeStyle style = ShapeStyle::Either;
    std::optional<FretRegion> region;
    Difficulty maxDifficulty = Difficulty::VeryHard;
    bool partialShapes = false;

    bool operator==(const ShapePreferences&) const = default;
};

struct Profile
{
    Tuning tuning = standardTuning();
    int capo = 0;
    int highestFret = kDefaultHighestFret;
    int maxSpan = 4;
    int maxFingers = kHandFingers;
    ShapePreferences preferences;

    [[nodiscard]] Profile clamped() const;
    [[nodiscard]] int fretsAboveCapo() const { return highestFret - capo; }
    [[nodiscard]] int minSoundingStrings() const;

    bool operator==(const Profile&) const = default;
};

} // namespace guitarcomposer::guitar
