// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/math/FloatCompare.h"

#include <catch2/catch_test_macros.hpp>
#include <limits>

using namespace guitarcomposer::math;

namespace
{

constexpr double kTenth = 0.1;
constexpr double kFifth = 0.2;
constexpr double kSum = 0.3;
constexpr double kSixteenthTriplet = 1.0 / 6.0;
constexpr double kInfinity = std::numeric_limits<double>::infinity();

double summed(const double step, const int count)
{
    double total = 0.0;
    for (int index = 0; index < count; ++index)
    {
        total += step;
    }
    return total;
}

} // namespace

TEST_CASE("lengths summed one by one equal their product", "[float-compare]")
{
    constexpr int kSlots = 96;
    CHECK(almostEqual(summed(kSixteenthTriplet, kSlots), kSixteenthTriplet * kSlots));
    CHECK(almostEqual(summed(kTenth, kSlots), kTenth * kSlots));
}

TEST_CASE("a rounding error left after subtraction equals zero", "[float-compare]")
{
    CHECK(almostEqual(kTenth + kFifth - kSum, 0.0));
    CHECK(almostEqual(0.0, kTenth + kFifth - kSum));
}

TEST_CASE("values a musical step apart are not equal", "[float-compare]")
{
    constexpr double kBarStart = 64.0;
    constexpr double kTick = 1.0 / 960.0;
    CHECK_FALSE(almostEqual(kBarStart, kBarStart + kSixteenthTriplet));
    CHECK_FALSE(almostEqual(kBarStart, kBarStart + kTick));
    CHECK_FALSE(almostEqual(0.0, kTick));
}

TEST_CASE("infinity equals only itself and NaN equals nothing", "[float-compare]")
{
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    CHECK(almostEqual(kInfinity, kInfinity));
    CHECK_FALSE(almostEqual(kInfinity, std::numeric_limits<double>::max()));
    CHECK_FALSE(almostEqual(kInfinity, -kInfinity));
    CHECK_FALSE(almostEqual(kNaN, kNaN));
}
