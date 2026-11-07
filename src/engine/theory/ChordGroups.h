// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"

#include <array>
#include <cstdint>

namespace guitarcomposer::theory
{

enum class ChordGroup : std::uint8_t
{
    MajorMinor,
    Power,
    Suspended,
    SixthsAndAdded,
    Sevenths,
    Extended,
    DiminishedAugmented,
    Altered
};

inline constexpr std::array kChordGroups{ChordGroup::MajorMinor,          ChordGroup::Power,    ChordGroup::Suspended,
                                         ChordGroup::SixthsAndAdded,      ChordGroup::Sevenths, ChordGroup::Extended,
                                         ChordGroup::DiminishedAugmented, ChordGroup::Altered};

class ChordGroupSet
{
  public:
    constexpr ChordGroupSet() = default;

    static constexpr ChordGroupSet all()
    {
        ChordGroupSet set;
        for (const auto group : kChordGroups)
        {
            set = set.with(group);
        }
        return set;
    }

    [[nodiscard]] constexpr bool empty() const { return mask_ == 0; }
    [[nodiscard]] constexpr bool contains(const ChordGroup group) const { return (mask_ & bit(group)) != 0; }
    [[nodiscard]] constexpr bool containsAll(const ChordGroupSet other) const { return (other.mask_ & ~mask_) == 0; }
    [[nodiscard]] constexpr ChordGroupSet with(const ChordGroup group) const
    {
        return ChordGroupSet{static_cast<std::uint8_t>(mask_ | bit(group))};
    }
    [[nodiscard]] constexpr ChordGroupSet without(const ChordGroup group) const
    {
        return ChordGroupSet{static_cast<std::uint8_t>(mask_ & ~bit(group))};
    }

    bool operator==(const ChordGroupSet&) const = default;

  private:
    explicit constexpr ChordGroupSet(const std::uint8_t mask) : mask_(mask) {}

    static constexpr std::uint8_t bit(const ChordGroup group)
    {
        return static_cast<std::uint8_t>(1U << static_cast<std::uint8_t>(group));
    }

    std::uint8_t mask_ = 0;
};

ChordGroupSet chordGroupsOf(const ChordQuality& quality);

} // namespace guitarcomposer::theory
