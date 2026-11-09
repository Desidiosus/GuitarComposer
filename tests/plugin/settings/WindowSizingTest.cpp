// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/WindowSizing.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

constexpr WindowSize kFullHd{.width = 1920, .height = 1080};
constexpr WindowSize kSmallLaptop{.width = 1366, .height = 768};
constexpr WindowSize kSmallPreset{.width = 1440, .height = 900};
constexpr WindowSize kMediumPreset{.width = 1600, .height = 1000};

} // namespace

TEST_CASE("window sizes larger than the screen are not offered", "[window-sizing]")
{
    CHECK(offeredWindowSizes(kMediumPreset) == std::vector{kMinimumWindowSize, kSmallPreset, kMediumPreset});
}

TEST_CASE("a 4K screen offers 1440p and 2160p", "[window-sizing]")
{
    const auto offered = offeredWindowSizes({.width = 3840, .height = 2160});
    CHECK(offered.size() == kWindowSizePresets.size());
    CHECK(offered.back() == WindowSize{3840, 2160});
}

TEST_CASE("a dragged window shows the nearest offered size", "[window-sizing]")
{
    CHECK(nearestWindowSize({1590, 980}, offeredWindowSizes(kFullHd)) == kMediumPreset);
}

TEST_CASE("a window at a preset shows that preset", "[window-sizing]")
{
    CHECK(nearestWindowSize(kSmallPreset, offeredWindowSizes(kFullHd)) == kSmallPreset);
}

TEST_CASE("a window larger than every offer shows the largest", "[window-sizing]")
{
    CHECK(nearestWindowSize({3000, 1800}, offeredWindowSizes(kFullHd)) == kFullHd);
}

TEST_CASE("no size is shown when none are offered", "[window-sizing]")
{
    CHECK_FALSE(nearestWindowSize(kFullHd, {}).has_value());
}

TEST_CASE("a small screen offers no window sizes", "[window-sizing]")
{
    CHECK(offeredWindowSizes(kSmallLaptop).empty());
}

TEST_CASE("a size below the minimum opens at the minimum", "[window-sizing]")
{
    CHECK(fittedWindowSize({1000, 600}, kFullHd) == kMinimumWindowSize);
}

TEST_CASE("a saved size larger than the screen opens at the screen size", "[window-sizing]")
{
    CHECK(fittedWindowSize({2560, 1440}, kFullHd) == kFullHd);
}

TEST_CASE("a screen smaller than the minimum still opens at the minimum", "[window-sizing]")
{
    CHECK(fittedWindowSize(kMinimumWindowSize, kSmallLaptop) == kMinimumWindowSize);
}

TEST_CASE("a resized window is remembered once it settles", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized(kSmallPreset, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs - 1).has_value());
    CHECK(tracker.settled(kResizeSettleMs) == kSmallPreset);
    CHECK_FALSE(tracker.settled(2 * kResizeSettleMs).has_value());
}

TEST_CASE("a size still settling can be saved when the window closes", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    CHECK_FALSE(tracker.pending().has_value());
    tracker.resized(kSmallPreset, 0);
    CHECK(tracker.pending() == kSmallPreset);
}

TEST_CASE("a settled size is no longer pending", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized(kSmallPreset, 0);
    REQUIRE(tracker.settled(kResizeSettleMs).has_value());
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("laying out again at the same size is not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized(kMinimumWindowSize, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs).has_value());
}

TEST_CASE("a window size picked in settings is not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings(kMediumPreset, 0);
    tracker.resized(kMediumPreset, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs).has_value());
}

TEST_CASE("sizes echoed right after a settings change are not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings(kMediumPreset, 0);
    tracker.resized(kMinimumWindowSize, 1);
    tracker.resized(kMediumPreset, 2);
    CHECK_FALSE(tracker.settled(kResizeSettleMs + 2).has_value());
}

TEST_CASE("a settings change at the same size keeps a pending drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized(kSmallPreset, 0);
    tracker.resizedBySettings(kSmallPreset, 1);
    CHECK(tracker.settled(kResizeSettleMs) == kSmallPreset);
}

TEST_CASE("a settings change at the same size does not ignore a new drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings(kMinimumWindowSize, 0);
    tracker.resized(kSmallPreset, 1);
    CHECK(tracker.pending() == kSmallPreset);
}

TEST_CASE("a settings change to a new size replaces a pending drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resized(kSmallPreset, 0);
    tracker.resizedBySettings(kMediumPreset, 1);
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("host adjustments right after the window shows are not remembered", "[window-sizing]")
{
    constexpr std::uint32_t kShownAtMs = 5000;
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.expectSettling(kShownAtMs);
    tracker.resized(kSmallPreset, kShownAtMs + kResizeSettleMs - 1);
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("a drag after the window has settled is remembered", "[window-sizing]")
{
    constexpr std::uint32_t kShownAtMs = 5000;
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.expectSettling(kShownAtMs);
    tracker.resized(kSmallPreset, kShownAtMs + kResizeSettleMs);
    CHECK(tracker.pending() == kSmallPreset);
}

TEST_CASE("a drag after a settings change is remembered again", "[window-sizing]")
{
    WindowSizeTracker tracker(kMinimumWindowSize);
    tracker.resizedBySettings(kMediumPreset, 0);
    tracker.resized({.width = 1700, .height = 1000}, kResizeSettleMs);
    CHECK(tracker.settled(2 * kResizeSettleMs) == WindowSize{1700, 1000});
}
