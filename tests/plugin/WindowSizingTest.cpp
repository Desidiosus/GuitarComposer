// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/WindowSizing.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

constexpr WindowSize kFullHd{.width = 1920, .height = 1080};
constexpr WindowSize kSmallLaptop{.width = 1366, .height = 768};

} // namespace

TEST_CASE("the minimum window grows with the scale", "[window-sizing]")
{
    CHECK(minimumWindowSize(100) == kMinimumWindowSize);
    CHECK(minimumWindowSize(125) == WindowSize{1600, 1000});
    CHECK(minimumWindowSize(90) == WindowSize{1152, 720});
}

TEST_CASE("only scales whose minimum fits the screen are offered", "[window-sizing]")
{
    CHECK(offeredScales(kFullHd) == std::vector{90, 100, 110, 125});
}

TEST_CASE("the smallest scale is offered even on a tiny screen", "[window-sizing]")
{
    CHECK(offeredScales({800, 600}) == std::vector{90});
}

TEST_CASE("window sizes below the scaled minimum are not offered", "[window-sizing]")
{
    CHECK(offeredWindowSizes(125, kFullHd) == std::vector<WindowSize>{{1600, 1000}, {1920, 1080}});
}

TEST_CASE("window sizes larger than the screen are not offered", "[window-sizing]")
{
    CHECK(offeredWindowSizes(100, {1600, 1000}) ==
          std::vector<WindowSize>{{1280, 800}, {1440, 900}, {1600, 1000}});
}

TEST_CASE("a small screen offers no window sizes", "[window-sizing]")
{
    CHECK(offeredWindowSizes(100, kSmallLaptop).empty());
}

TEST_CASE("the largest scales offer no window sizes", "[window-sizing]")
{
    constexpr WindowSize kUltraHd{.width = 3840, .height = 2160};
    CHECK(offeredWindowSizes(140, kUltraHd).empty());
    CHECK(offeredWindowSizes(160, kUltraHd).empty());
}

TEST_CASE("a saved size below the scaled minimum opens at the minimum", "[window-sizing]")
{
    CHECK(openingWindowSize(kMinimumWindowSize, 125, kFullHd) == WindowSize{1600, 1000});
}

TEST_CASE("a saved size larger than the screen opens at the screen size", "[window-sizing]")
{
    CHECK(openingWindowSize({2560, 1440}, 100, kFullHd) == kFullHd);
}

TEST_CASE("a screen smaller than the minimum still opens at the minimum", "[window-sizing]")
{
    CHECK(openingWindowSize(kMinimumWindowSize, 100, kSmallLaptop) == kMinimumWindowSize);
}

TEST_CASE("a dragged size matches no preset", "[window-sizing]")
{
    CHECK(presetIndexOf({1440, 900}) == 1U);
    CHECK_FALSE(presetIndexOf({1441, 900}).has_value());
}
