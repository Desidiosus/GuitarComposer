// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Tuning.h"

#include <cstdint>
#include <initializer_list>
#include <optional>

namespace guitarcomposer::guitar
{

inline constexpr int kMinSpan = 2;
inline constexpr int kMaxSpan = 7;
inline constexpr int kMinRegionFrets = 4;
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

class DifficultySet
{
  public:
    constexpr DifficultySet() = default;

    static constexpr DifficultySet of(const std::initializer_list<Difficulty> levels)
    {
        DifficultySet set;
        for (const auto level : levels)
        {
            set = set.with(level);
        }
        return set;
    }
    static constexpr DifficultySet all()
    {
        return of({Difficulty::Easy, Difficulty::Medium, Difficulty::Hard, Difficulty::VeryHard});
    }

    [[nodiscard]] constexpr bool empty() const { return mask_ == 0; }
    [[nodiscard]] constexpr bool contains(const Difficulty level) const { return (mask_ & bit(level)) != 0; }
    [[nodiscard]] constexpr DifficultySet with(const Difficulty level) const
    {
        return DifficultySet{static_cast<std::uint8_t>(mask_ | bit(level))};
    }

    bool operator==(const DifficultySet&) const = default;

  private:
    explicit constexpr DifficultySet(const std::uint8_t mask) : mask_(mask) {}

    static constexpr std::uint8_t bit(const Difficulty level)
    {
        return static_cast<std::uint8_t>(1U << static_cast<unsigned>(level));
    }

    std::uint8_t mask_ = 0;
};

struct FretRegion
{
    int low = 0;
    int high = kDefaultHighestFret;

    [[nodiscard]] FretRegion clamped() const;

    bool operator==(const FretRegion&) const = default;
};

struct ShapePreferences
{
    ShapeStyle style = ShapeStyle::Either;
    std::optional<FretRegion> region;
    DifficultySet difficulties = DifficultySet::all();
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
