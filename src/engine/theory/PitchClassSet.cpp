// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/PitchClassSet.h"

#include "engine/theory/Arithmetic.h"

#include <bit>

namespace guitarcomposer::theory
{
namespace
{

constexpr auto kFullMask = static_cast<std::uint16_t>(kPitchClassSetCount - 1);

std::uint16_t bitFor(const int pitchClass)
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

PitchClassSet PitchClassSet::of(const std::initializer_list<int> pitchClasses)
{
    PitchClassSet set;
    for (const int pitchClass : pitchClasses)
    {
        set.mask_ |= bitFor(pitchClass);
    }
    return set;
}

int PitchClassSet::size() const
{
    return std::popcount(mask_);
}

bool PitchClassSet::contains(const int pitchClass) const
{
    return (mask_ & bitFor(pitchClass)) != 0;
}

PitchClassSet PitchClassSet::with(const int pitchClass) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ | bitFor(pitchClass)));
}

PitchClassSet PitchClassSet::without(const int pitchClass) const
{
    return fromMask(static_cast<std::uint16_t>(mask_ & ~bitFor(pitchClass)));
}

PitchClassSet PitchClassSet::transposed(const int semitones) const
{
    const auto shift = static_cast<unsigned>(positiveModulo(semitones, kSemitonesPerOctave));
    const unsigned wide = mask_;
    return fromMask(
        static_cast<std::uint16_t>((wide << shift) | (wide >> (unsigned{kSemitonesPerOctave} - shift))));
}

bool PitchClassSet::isSubsetOf(const PitchClassSet other) const
{
    return (mask_ & other.mask_) == mask_;
}

int PitchClassSet::distance(const PitchClassSet other) const
{
    return std::popcount(static_cast<std::uint16_t>(mask_ ^ other.mask_));
}

std::vector<int> PitchClassSet::pitchClasses() const
{
    std::vector<int> result;
    for (int pitchClass = 0; pitchClass < kSemitonesPerOctave; ++pitchClass)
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
