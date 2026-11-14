// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

struct Profile;

inline constexpr std::int32_t kMutedString = -1;
inline constexpr std::int32_t kFirstFret = 1;

constexpr bool isSounding(const std::int32_t fret)
{
    return fret != kMutedString;
}

struct Shape
{
    /// One entry per string, thickest first.
    std::vector<std::int32_t> frets;

    [[nodiscard]] static Shape muted(std::int32_t stringCount);

    [[nodiscard]] std::int32_t stringCount() const { return static_cast<std::int32_t>(frets.size()); }
    [[nodiscard]] std::int32_t fretOn(const std::int32_t string) const
    {
        return frets[static_cast<std::size_t>(string)];
    }
    [[nodiscard]] std::int32_t midiOn(std::int32_t string, const Tuning& tuning, std::int32_t capo) const;
    [[nodiscard]] bool sounds(std::int32_t string) const;
    [[nodiscard]] std::int32_t soundingCount() const;
    [[nodiscard]] bool usesOpenStrings() const;
    [[nodiscard]] std::optional<std::int32_t> lowestFret() const;
    [[nodiscard]] std::optional<std::int32_t> highestFret() const;
    [[nodiscard]] bool fitsOnNeck(const Profile& profile) const;
    [[nodiscard]] std::int32_t span() const;
    [[nodiscard]] std::int32_t innerMutedCount() const;
    [[nodiscard]] std::vector<std::int32_t> midiNotes(const Tuning& tuning, std::int32_t capo) const;
    [[nodiscard]] std::vector<std::int32_t> midiNotes(const Profile& profile) const;
    /// The pitch class of the lowest sounding note, or nothing when every string is muted.
    [[nodiscard]] std::optional<std::int32_t> bassPitchClass(const Profile& profile) const;
    /// The sounding strings that play \p pitchClass, thickest first.
    [[nodiscard]] std::vector<std::int32_t> stringsPlaying(std::int32_t pitchClass, const Profile& profile) const;
    [[nodiscard]] Shape movedBy(std::int32_t distance) const;

    bool operator==(const Shape&) const = default;
    auto operator<=>(const Shape&) const = default;
};

/// "x32010", or dash-separated ("x-10-12-12-x") when a fret has two digits.
std::string formatShape(const Shape& shape);
std::optional<Shape> parseShape(std::string_view text);
bool playsExactly(const Shape& shape, std::span<const std::int32_t> midiNotes, const Tuning& tuning, std::int32_t capo);

class ShapeKey
{
  public:
    static ShapeKey of(const Shape& shape, const Tuning& tuning);
    static ShapeKey of(const Shape& shape, std::span<const std::int32_t> stringIntervals);
    static std::optional<ShapeKey> parse(std::string_view text);

    [[nodiscard]] std::string toString() const;
    [[nodiscard]] bool movable() const { return movable_; }
    [[nodiscard]] Shape pattern() const { return Shape{pattern_}; }
    [[nodiscard]] bool fits(const Tuning& tuning) const;
    [[nodiscard]] bool fits(std::span<const std::int32_t> stringIntervals) const;

    bool operator==(const ShapeKey&) const = default;
    auto operator<=>(const ShapeKey&) const = default;

  private:
    ShapeKey() = default;

    std::vector<std::int32_t> intervals_;
    bool movable_ = false;
    std::vector<std::int32_t> pattern_;
};

} // namespace guitarcomposer::guitar
