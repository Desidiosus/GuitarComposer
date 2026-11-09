// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <span>
#include <vector>

namespace guitarcomposer::theory
{

inline constexpr std::size_t kPitchClassSetCount = std::size_t{1} << kSemitonesPerOctave;

class PitchClassSet
{
  public:
    PitchClassSet() = default;

    static PitchClassSet fromMask(std::uint16_t mask);

    template <std::ranges::input_range Notes> static PitchClassSet of(Notes&& notes)
    {
        PitchClassSet set;
        for (const std::int32_t note : notes)
        {
            set = set.with(note);
        }
        return set;
    }
    static PitchClassSet of(const std::initializer_list<std::int32_t> notes) { return of(std::span(notes)); }

    [[nodiscard]] std::uint16_t mask() const { return mask_; }
    [[nodiscard]] bool empty() const { return mask_ == 0; }
    [[nodiscard]] std::int32_t size() const;
    [[nodiscard]] bool contains(std::int32_t pitchClass) const;
    [[nodiscard]] PitchClassSet with(std::int32_t pitchClass) const;
    [[nodiscard]] PitchClassSet without(std::int32_t pitchClass) const;
    [[nodiscard]] PitchClassSet transposed(std::int32_t semitones) const;
    [[nodiscard]] bool isSubsetOf(PitchClassSet other) const;
    [[nodiscard]] std::int32_t distance(PitchClassSet other) const;
    [[nodiscard]] std::vector<std::int32_t> pitchClasses() const;

    PitchClassSet operator|(PitchClassSet other) const;
    PitchClassSet operator&(PitchClassSet other) const;
    PitchClassSet operator-(PitchClassSet other) const;
    bool operator==(const PitchClassSet&) const = default;

  private:
    std::uint16_t mask_ = 0;
};

} // namespace guitarcomposer::theory
