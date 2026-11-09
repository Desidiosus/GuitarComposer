// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"

#include <cassert>
#include <cstdint>

namespace guitarcomposer::theory
{

constexpr std::int32_t positiveModulo(const std::int32_t value, const std::int32_t modulus)
{
    assert(modulus > 0);
    const std::int32_t remainder = value % modulus;
    return remainder < 0 ? remainder + modulus : remainder;
}

constexpr std::int32_t floorDivide(const std::int32_t value, const std::int32_t divisor)
{
    assert(divisor > 0);
    return (value - positiveModulo(value, divisor)) / divisor;
}

constexpr std::int32_t pitchClassOf(const std::int32_t semitones)
{
    return positiveModulo(semitones, kSemitonesPerOctave);
}

} // namespace guitarcomposer::theory
