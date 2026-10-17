// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Tuning.h"

#include <compare>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

struct Profile;

inline constexpr int kMutedString = -1;
inline constexpr int kFirstFret = 1;

constexpr bool isSounding(const int fret)
{
    return fret != kMutedString;
}

struct Shape
{
    // One entry per string, thickest first.
    std::vector<int> frets;

    [[nodiscard]] int stringCount() const { return static_cast<int>(frets.size()); }
    [[nodiscard]] bool sounds(int string) const;
    [[nodiscard]] int soundingCount() const;
    [[nodiscard]] bool usesOpenStrings() const;
    [[nodiscard]] std::optional<int> lowestFret() const;
    [[nodiscard]] std::optional<int> highestFret() const;
    [[nodiscard]] int span() const;
    [[nodiscard]] int innerMutedCount() const;
    [[nodiscard]] std::vector<int> midiNotes(const Tuning& tuning, int capo) const;
    [[nodiscard]] std::vector<int> midiNotes(const Profile& profile) const;
    [[nodiscard]] Shape movedBy(int distance) const;

    bool operator==(const Shape&) const = default;
    auto operator<=>(const Shape&) const = default;
};

// "x32010", or dash-separated ("x-10-12-12-x") when a fret has two digits.
std::string formatShape(const Shape& shape);

class ShapeKey
{
  public:
    static ShapeKey of(const Shape& shape, const Tuning& tuning);
    static ShapeKey of(const Shape& shape, std::vector<int> stringIntervals);
    static std::optional<ShapeKey> parse(std::string_view text);

    [[nodiscard]] std::string toString() const;
    [[nodiscard]] bool movable() const { return movable_; }

    bool operator==(const ShapeKey&) const = default;
    auto operator<=>(const ShapeKey&) const = default;

  private:
    ShapeKey() = default;

    std::vector<int> intervals_;
    bool movable_ = false;
    std::vector<int> pattern_;
};

} // namespace guitarcomposer::guitar
