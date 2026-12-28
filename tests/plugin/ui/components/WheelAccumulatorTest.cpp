// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/WheelAccumulator.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::plugin;

namespace
{

constexpr std::int32_t kMovementsPerNotch = 16;
constexpr float kSmallMovement = kNotchDistance / static_cast<float>(kMovementsPerNotch);

std::int32_t addMovements(WheelAccumulator& wheelAccumulator, const std::int32_t count, const float distance)
{
    std::int32_t steps = 0;
    for (std::int32_t movement = 0; movement < count; ++movement)
    {
        steps += wheelAccumulator.addDistance(distance);
    }
    return steps;
}

} // namespace

TEST_CASE("each notch of the wheel is one step in its direction", "[wheel]")
{
    WheelAccumulator wheelAccumulator;
    CHECK(wheelAccumulator.addDistance(kNotchDistance) == 1);
    CHECK(wheelAccumulator.addDistance(kNotchDistance) == 1);
    CHECK(wheelAccumulator.addDistance(-kNotchDistance) == -1);
    CHECK(wheelAccumulator.addDistance(-kNotchDistance) == -1);
}

TEST_CASE("several notches at once are as many steps", "[wheel]")
{
    WheelAccumulator wheelAccumulator;
    CHECK(wheelAccumulator.addDistance(3.0f * kNotchDistance) == 3);
    CHECK(wheelAccumulator.addDistance(-2.0f * kNotchDistance) == -2);
}

TEST_CASE("small movements add up to a step at the distance of a notch", "[wheel]")
{
    for (const std::int32_t direction : {1, -1})
    {
        CAPTURE(direction);
        WheelAccumulator wheelAccumulator;
        const float distance = static_cast<float>(direction) * kSmallMovement;
        CHECK(addMovements(wheelAccumulator, kMovementsPerNotch - 1, distance) == 0);
        CHECK(wheelAccumulator.addDistance(distance) == direction);
        CHECK(addMovements(wheelAccumulator, kMovementsPerNotch - 1, distance) == 0);
        CHECK(wheelAccumulator.addDistance(distance) == direction);
    }
}

TEST_CASE("distance past a notch counts towards the next step", "[wheel]")
{
    for (const std::int32_t direction : {1, -1})
    {
        CAPTURE(direction);
        WheelAccumulator wheelAccumulator;
        const float notch = static_cast<float>(direction) * kNotchDistance;
        CHECK(wheelAccumulator.addDistance(1.5f * notch) == direction);
        CHECK(wheelAccumulator.addDistance(0.5f * notch) == direction);
    }
}

TEST_CASE("small movements back and forth make no step", "[wheel]")
{
    WheelAccumulator wheelAccumulator;
    for (std::int32_t repetition = 0; repetition < kMovementsPerNotch; ++repetition)
    {
        CHECK(addMovements(wheelAccumulator, kMovementsPerNotch / 2, kSmallMovement) == 0);
        CHECK(addMovements(wheelAccumulator, kMovementsPerNotch / 2, -kSmallMovement) == 0);
    }
}
