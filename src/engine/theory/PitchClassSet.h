// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace guitarcomposer::theory
{

inline constexpr std::size_t kPitchClassSetCount = std::size_t{1} << kSemitonesPerOctave;

class PitchClassSet
{
  public:
    PitchClassSet() = default;

    static PitchClassSet fromMask(std::uint16_t mask);
    static PitchClassSet of(std::initializer_list<int> pitchClasses);

    [[nodiscard]] std::uint16_t mask() const { return mask_; }
    [[nodiscard]] bool empty() const { return mask_ == 0; }
    [[nodiscard]] int size() const;
    [[nodiscard]] bool contains(int pitchClass) const;
    [[nodiscard]] PitchClassSet with(int pitchClass) const;
    [[nodiscard]] PitchClassSet without(int pitchClass) const;
    [[nodiscard]] PitchClassSet transposed(int semitones) const;
    [[nodiscard]] bool isSubsetOf(PitchClassSet other) const;
    [[nodiscard]] int distance(PitchClassSet other) const;
    [[nodiscard]] std::vector<int> pitchClasses() const;

    PitchClassSet operator|(PitchClassSet other) const;
    PitchClassSet operator&(PitchClassSet other) const;
    PitchClassSet operator-(PitchClassSet other) const;
    bool operator==(const PitchClassSet&) const = default;

  private:
    std::uint16_t mask_ = 0;
};

} // namespace guitarcomposer::theory
