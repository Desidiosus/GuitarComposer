// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"

#include <cstdint>
#include <initializer_list>
#include <optional>

namespace guitarcomposer::guitar
{

inline constexpr std::int32_t kMinSpan = 2;
inline constexpr std::int32_t kMaxSpan = 7;
inline constexpr std::int32_t kMinRegionFrets = 4;
inline constexpr std::int32_t kHandFingers = 4;
inline constexpr std::int32_t kDefaultHighestFret = 12;
inline constexpr std::int32_t kMinSoundingStrings = 3;
inline constexpr std::int32_t kUnplayedStringsAllowed = 2;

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
    /// Keeps the last level, because a set without one would rule out every shape.
    [[nodiscard]] constexpr DifficultySet toggled(const Difficulty level) const
    {
        const DifficultySet result{static_cast<std::uint8_t>(mask_ ^ bit(level))};
        return result.empty() ? *this : result;
    }

    bool operator==(const DifficultySet&) const = default;

  private:
    explicit constexpr DifficultySet(const std::uint8_t mask) : mask_(mask) {}

    static constexpr std::uint8_t bit(const Difficulty level)
    {
        return static_cast<std::uint8_t>(1U << static_cast<std::uint32_t>(level));
    }

    std::uint8_t mask_ = 0;
};

struct FretRegion
{
    std::int32_t low = 0;
    std::int32_t high = kDefaultHighestFret;

    [[nodiscard]] FretRegion clamped() const;

    bool operator==(const FretRegion&) const = default;
};

struct ShapePreferences
{
    std::optional<FretRegion> region = {};
    DifficultySet difficulties = DifficultySet::all();
    bool partialShapes = false;

    bool operator==(const ShapePreferences&) const = default;
};

struct Profile
{
    Tuning tuning = standardTuning();
    std::int32_t capo = 0;
    std::int32_t highestFret = kDefaultHighestFret;
    std::int32_t maxSpan = 4;
    std::int32_t maxFingers = kHandFingers;
    ShapePreferences preferences = {};

    [[nodiscard]] Profile clamped() const;
    [[nodiscard]] std::int32_t fretsAboveCapo() const { return highestFret - capo; }
    [[nodiscard]] std::int32_t minSoundingStrings() const;

    bool operator==(const Profile&) const = default;
};

} // namespace guitarcomposer::guitar
