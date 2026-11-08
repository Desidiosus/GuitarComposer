// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "engine/theory/Errors.h"
#include "engine/theory/pitch/Note.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <cassert>
#include <compare>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

namespace guitarcomposer::theory
{

enum class IntervalQuality : std::uint8_t
{
    DoublyDiminished,
    Diminished,
    Minor,
    Major,
    Perfect,
    Augmented,
    DoublyAugmented
};

class Interval
{
  public:
    constexpr explicit Interval(const std::int32_t number, const std::int32_t alteration = kNatural)
        : number_(number), alteration_(alteration)
    {
        assert(number >= 1);
    }

    [[nodiscard]] std::int32_t number() const { return number_; }
    [[nodiscard]] std::int32_t alteration() const { return alteration_; }
    [[nodiscard]] std::int32_t simpleNumber() const;
    [[nodiscard]] std::int32_t semitones() const;
    [[nodiscard]] std::int32_t pitchClassOffset() const;
    [[nodiscard]] std::int32_t fifths() const;
    [[nodiscard]] IntervalQuality quality() const;
    [[nodiscard]] std::string token(Accidentals accidentals = Accidentals::Ascii) const;
    [[nodiscard]] std::string longName() const;

    auto operator<=>(const Interval&) const = default;

  private:
    std::int32_t number_ = 1;
    std::int32_t alteration_ = 0;
};

inline constexpr Interval kPerfectUnison{1};
inline constexpr Interval kDiminishedSecond{2, kDoubleFlat};
inline constexpr Interval kMinorSecond{2, kFlat};
inline constexpr Interval kMajorSecond{2};
inline constexpr Interval kMinorThird{3, kFlat};
inline constexpr Interval kMajorThird{3};
inline constexpr Interval kPerfectFourth{4};
inline constexpr Interval kAugmentedFourth{4, kSharp};
inline constexpr Interval kDiminishedFifth{5, kFlat};
inline constexpr Interval kPerfectFifth{5};
inline constexpr Interval kAugmentedFifth{5, kSharp};
inline constexpr Interval kMinorSixth{6, kFlat};
inline constexpr Interval kMajorSixth{6};
inline constexpr Interval kDiminishedSeventh{7, kDoubleFlat};
inline constexpr Interval kMinorSeventh{7, kFlat};
inline constexpr Interval kMajorSeventh{7};
inline constexpr Interval kAugmentedSeventh{7, kSharp};
inline constexpr Interval kMinorNinth{9, kFlat};
inline constexpr Interval kMajorNinth{9};
inline constexpr Interval kAugmentedNinth{9, kSharp};
inline constexpr Interval kPerfectEleventh{11};
inline constexpr Interval kAugmentedEleventh{11, kSharp};
inline constexpr Interval kMinorThirteenth{13, kFlat};
inline constexpr Interval kMajorThirteenth{13};

std::expected<Interval, ParseError> parseInterval(std::string_view token);
Interval intervalForSemitones(std::int32_t semitones);
Interval enharmonic(Interval interval, std::int32_t steps);
Interval intervalBetween(Note from, Note to);
Note transpose(Note note, Interval interval);
PitchClassSet pitchClassMask(std::span<const Interval> intervals);

} // namespace guitarcomposer::theory
