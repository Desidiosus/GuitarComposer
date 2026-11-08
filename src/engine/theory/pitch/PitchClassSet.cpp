// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/PitchClassSet.h"

#include "engine/theory/pitch/Arithmetic.h"

#include <bit>
#include <cstdint>

namespace guitarcomposer::theory
{
namespace
{

constexpr auto kFullMask = static_cast<std::uint16_t>(kPitchClassSetCount - 1);

std::uint16_t bitFor(const std::int32_t pitchClass)
{
    return static_cast<std::uint16_t>(1u << positiveModulo(pitchClass, kSemitonesPerOctave));
}

} // namespace

PitchClassSet PitchClassSet::fromMask(const std::uint16_t mask)
{
    PitchClassSet set;
    set.mask_ = mask & kFullMask;
    return set;
}

PitchClassSet PitchClassSet::of(const std::initializer_list<std::int32_t> pitchClasses)
{
    PitchClassSet set;
    for (const std::int32_t pitchClass : pitchClasses)
    {
        set.mask_ |= bitFor(pitchClass);
    }
    return set;
}

std::int32_t PitchClassSet::size() const
{
    return std::popcount(mask_);
}

bool PitchClassSet::contains(const std::int32_t pitchClass) const
{
    return (mask_ & bitFor(pitchClass)) != 0;
}

PitchClassSet PitchClassSet::with(const std::int32_t pitchClass) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ | bitFor(pitchClass)));
}

PitchClassSet PitchClassSet::without(const std::int32_t pitchClass) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ & ~bitFor(pitchClass)));
}

PitchClassSet PitchClassSet::transposed(const std::int32_t semitones) const
{
    const auto shift = static_cast<std::uint32_t>(positiveModulo(semitones, kSemitonesPerOctave));
    const std::uint32_t wide = mask_;
    return fromMask(
        static_cast<std::uint16_t>((wide << shift) | (wide >> (std::uint32_t{kSemitonesPerOctave} - shift))));
}

bool PitchClassSet::isSubsetOf(const PitchClassSet other) const
{
    return (mask_ & other.mask_) == mask_;
}

std::int32_t PitchClassSet::distance(const PitchClassSet other) const
{
    return std::popcount(static_cast<std::uint16_t>(mask_ ^ other.mask_));
}

std::vector<std::int32_t> PitchClassSet::pitchClasses() const
{
    std::vector<std::int32_t> result;
    for (std::int32_t pitchClass = 0; pitchClass < kSemitonesPerOctave; ++pitchClass)
    {
        if (contains(pitchClass))
        {
            result.push_back(pitchClass);
        }
    }
    return result;
}

PitchClassSet PitchClassSet::operator|(const PitchClassSet other) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ | other.mask_));
}

PitchClassSet PitchClassSet::operator&(const PitchClassSet other) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ & other.mask_));
}

PitchClassSet PitchClassSet::operator-(const PitchClassSet other) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ & ~other.mask_));
}

} // namespace guitarcomposer::theory
