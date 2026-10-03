// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cassert>

namespace guitarcomposer::theory
{

constexpr int positiveModulo(const int value, const int modulus)
{
    assert(modulus > 0);
    const int remainder = value % modulus;
    return remainder < 0 ? remainder + modulus : remainder;
}

constexpr int floorDivide(const int value, const int divisor)
{
    assert(divisor > 0);
    return (value - positiveModulo(value, divisor)) / divisor;
}

} // namespace guitarcomposer::theory
