// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/StateValues.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <limits>

using namespace guitarcomposer::plugin;

TEST_CASE("stored integers accept the full 32-bit range", "[state]")
{
    CHECK(integerFrom(juce::var("2147483647")) == std::numeric_limits<std::int32_t>::max());
    CHECK(integerFrom(juce::var("-2147483648")) == std::numeric_limits<std::int32_t>::min());
}

TEST_CASE("stored integers past the 32-bit range are rejected", "[state]")
{
    CHECK_FALSE(integerFrom(juce::var("2147483648")).has_value());
    CHECK_FALSE(integerFrom(juce::var("-2147483649")).has_value());
}
