// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/WindowSizing.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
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

TEST_CASE("window sizes larger than the screen are not offered", "[window-sizing]")
{
    CHECK(offeredWindowSizes({1600, 1000}) ==
          std::vector<WindowSize>{{1280, 800}, {1440, 900}, {1600, 1000}});
}

TEST_CASE("a small screen offers no window sizes", "[window-sizing]")
{
    CHECK(offeredWindowSizes(kSmallLaptop).empty());
}

TEST_CASE("a saved size below the scaled minimum opens at the minimum", "[window-sizing]")
{
    CHECK(fittedWindowSize(kMinimumWindowSize, 125, kFullHd) == WindowSize{1600, 1000});
}

TEST_CASE("a saved size larger than the screen opens at the screen size", "[window-sizing]")
{
    CHECK(fittedWindowSize({2560, 1440}, 100, kFullHd) == kFullHd);
}

TEST_CASE("a screen smaller than the minimum still opens at the minimum", "[window-sizing]")
{
    CHECK(fittedWindowSize(kMinimumWindowSize, 100, kSmallLaptop) == kMinimumWindowSize);
}

TEST_CASE("a new scale is applied to the current window size", "[window-sizing]")
{
    CHECK(rescaledWindowSize(kMinimumWindowSize, 100, 125, kFullHd) == WindowSize{1600, 1000});
    CHECK(rescaledWindowSize({1440, 900}, 100, 110, kFullHd) == WindowSize{1584, 990});
}

TEST_CASE("going back to the old scale restores the window size", "[window-sizing]")
{
    CHECK(rescaledWindowSize({1600, 1000}, 125, 100, kFullHd) == kMinimumWindowSize);
}

TEST_CASE("a rescaled window stops at the screen size", "[window-sizing]")
{
    CHECK(rescaledWindowSize(kFullHd, 100, 125, kFullHd) == kFullHd);
}

TEST_CASE("a rescaled window never drops below the scaled minimum", "[window-sizing]")
{
    CHECK(rescaledWindowSize(kMinimumWindowSize, 100, 125, kSmallLaptop) == WindowSize{1600, 1000});
}

TEST_CASE("a resized window is remembered once it settles", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized({1440, 900}, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs - 1).has_value());
    CHECK(tracker.settled(kResizeSettleMs) == WindowSize{1440, 900});
    CHECK_FALSE(tracker.settled(2 * kResizeSettleMs).has_value());
}

TEST_CASE("a size still settling can be saved when the window closes", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    CHECK_FALSE(tracker.pending().has_value());
    tracker.resized({1440, 900}, 0);
    CHECK(tracker.pending() == WindowSize{1440, 900});
}

TEST_CASE("a settled size is no longer pending", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized({1440, 900}, 0);
    REQUIRE(tracker.settled(kResizeSettleMs).has_value());
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("laying out again at the same size is not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized(kMinimumWindowSize, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs).has_value());
}

TEST_CASE("growth forced by a new scale is not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings({1600, 1000}, 0);
    tracker.resized({1600, 1000}, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs).has_value());
}

TEST_CASE("sizes echoed right after a settings change are not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings({1600, 1000}, 0);
    tracker.resized(kMinimumWindowSize, 1);
    tracker.resized({1600, 1000}, 2);
    CHECK_FALSE(tracker.settled(kResizeSettleMs + 2).has_value());
}

TEST_CASE("a settings change at the same size keeps a pending drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized({1440, 900}, 0);
    tracker.resizedBySettings({1440, 900}, 1);
    CHECK(tracker.settled(kResizeSettleMs) == WindowSize{1440, 900});
}

TEST_CASE("a settings change at the same size does not ignore a new drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings(kMinimumWindowSize, 0);
    tracker.resized({1440, 900}, 1);
    CHECK(tracker.pending() == WindowSize{1440, 900});
}

TEST_CASE("a settings change to a new size replaces a pending drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized({1440, 900}, 0);
    tracker.resizedBySettings({1600, 1000}, 1);
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("host adjustments right after the window shows are not remembered", "[window-sizing]")
{
    constexpr std::uint32_t kShownAtMs = 5000;
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.expectSettling(kShownAtMs);
    tracker.resized({1440, 900}, kShownAtMs + kResizeSettleMs - 1);
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("a drag after the window has settled is remembered", "[window-sizing]")
{
    constexpr std::uint32_t kShownAtMs = 5000;
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.expectSettling(kShownAtMs);
    tracker.resized({1440, 900}, kShownAtMs + kResizeSettleMs);
    CHECK(tracker.pending() == WindowSize{1440, 900});
}

TEST_CASE("a drag after a settings change is remembered again", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings({1600, 1000}, 0);
    tracker.resized({1700, 1000}, kResizeSettleMs);
    CHECK(tracker.settled(2 * kResizeSettleMs) == WindowSize{1700, 1000});
}
