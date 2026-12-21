// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/WindowSizing.h"

#include "plugin/settings/UserSettings.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <functional>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

constexpr WindowSize kFullHd{.width = 1920, .height = 1080};
constexpr WindowSize kSmallLaptop{.width = 1366, .height = 768};
constexpr WindowSize kSmallPreset{.width = 1440, .height = 900};
constexpr WindowSize kMediumPreset{.width = 1600, .height = 1000};
constexpr WindowSize kQuadHd{.width = 2560, .height = 1440};
constexpr std::int32_t kLargeFont = 150;

} // namespace

TEST_CASE("each font size has its own minimum window size", "[window-sizing]")
{
    CHECK(minimumWindowSize(90) == WindowSize{1176, 735});
    CHECK(minimumWindowSize(100) == kDefaultWindowSize);
    CHECK(minimumWindowSize(110) == WindowSize{1392, 870});
    CHECK(minimumWindowSize(125) == WindowSize{1528, 955});
    CHECK(minimumWindowSize(150) == WindowSize{1776, 1110});
}

TEST_CASE("the minimum window size is 16:10 at every font size", "[window-sizing]")
{
    for (const auto percent : kFontPercents)
    {
        const auto [width, height] = minimumWindowSize(percent);
        CHECK(width * kDefaultWindowSize.height == height * kDefaultWindowSize.width);
    }
}

TEST_CASE("a bigger font has a bigger minimum window size", "[window-sizing]")
{
    const auto heightFor = [](const std::int32_t percent) { return minimumWindowSize(percent).height; };
    CHECK(std::ranges::adjacent_find(kFontPercents, std::ranges::greater_equal{}, heightFor) == kFontPercents.end());
}

TEST_CASE("window sizes larger than the screen are not offered", "[window-sizing]")
{
    CHECK(offeredWindowSizes(kDefaultWindowSize, kMediumPreset) ==
          std::vector{kDefaultWindowSize, kSmallPreset, kMediumPreset});
}

TEST_CASE("a 4K screen offers 1440p and 2160p", "[window-sizing]")
{
    const auto offered = offeredWindowSizes(kDefaultWindowSize, {.width = 3840, .height = 2160});
    CHECK(offered.size() == kWindowSizePresets.size());
    CHECK(offered.back() == WindowSize{3840, 2160});
}

TEST_CASE("a dragged window shows the nearest offered size", "[window-sizing]")
{
    CHECK(nearestWindowSize({1590, 980}, offeredWindowSizes(kDefaultWindowSize, kFullHd)) == kMediumPreset);
}

TEST_CASE("a window at a preset shows that preset", "[window-sizing]")
{
    CHECK(nearestWindowSize(kSmallPreset, offeredWindowSizes(kDefaultWindowSize, kFullHd)) == kSmallPreset);
}

TEST_CASE("a window larger than every offer shows the largest", "[window-sizing]")
{
    CHECK(nearestWindowSize({3000, 1800}, offeredWindowSizes(kDefaultWindowSize, kFullHd)) == kFullHd);
}

TEST_CASE("no size is shown when none are offered", "[window-sizing]")
{
    CHECK_FALSE(nearestWindowSize(kFullHd, {}).has_value());
}

TEST_CASE("a small screen offers no window sizes", "[window-sizing]")
{
    CHECK(offeredWindowSizes(kDefaultWindowSize, kSmallLaptop).empty());
}

TEST_CASE("presets below the minimum are not offered", "[window-sizing]")
{
    CHECK(offeredWindowSizes(minimumWindowSize(kLargeFont), kQuadHd) == std::vector{kQuadHd});
}

TEST_CASE("no size is offered when the minimum is taller than the screen", "[window-sizing]")
{
    CHECK(offeredWindowSizes(minimumWindowSize(kLargeFont), kFullHd).empty());
}

TEST_CASE("a saved size below the minimum for the font opens at that minimum", "[window-sizing]")
{
    const auto minimum = minimumWindowSize(kLargeFont);
    CHECK(fittedWindowSize(kDefaultWindowSize, minimum, kQuadHd) == minimum);
}

TEST_CASE("only the dimension below the minimum grows", "[window-sizing]")
{
    const auto minimum = minimumWindowSize(kLargeFont);
    CHECK(fittedWindowSize(kFullHd, minimum, kQuadHd) == WindowSize{kFullHd.width, minimum.height});
}

TEST_CASE("a saved size larger than the screen opens at the screen size", "[window-sizing]")
{
    CHECK(fittedWindowSize(kQuadHd, kDefaultWindowSize, kFullHd) == kFullHd);
}

TEST_CASE("a minimum larger than the screen is kept", "[window-sizing]")
{
    const auto minimum = minimumWindowSize(kLargeFont);
    CHECK(fittedWindowSize(minimum, minimum, kFullHd) == minimum);
}

TEST_CASE("a resized window is remembered once it settles", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resized(kSmallPreset, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs - 1).has_value());
    CHECK(tracker.settled(kResizeSettleMs) == kSmallPreset);
    CHECK_FALSE(tracker.settled(2 * kResizeSettleMs).has_value());
}

TEST_CASE("a size still settling can be saved when the window closes", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    CHECK_FALSE(tracker.pending().has_value());
    tracker.resized(kSmallPreset, 0);
    CHECK(tracker.pending() == kSmallPreset);
}

TEST_CASE("a settled size is no longer pending", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resized(kSmallPreset, 0);
    REQUIRE(tracker.settled(kResizeSettleMs).has_value());
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("laying out again at the same size is not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resized(kDefaultWindowSize, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs).has_value());
}

TEST_CASE("a window size picked in settings is not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resizedBySettings(kMediumPreset, 0);
    tracker.resized(kMediumPreset, 0);
    CHECK_FALSE(tracker.settled(kResizeSettleMs).has_value());
}

TEST_CASE("sizes echoed right after a settings change are not remembered", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resizedBySettings(kMediumPreset, 0);
    tracker.resized(kDefaultWindowSize, 1);
    tracker.resized(kMediumPreset, 2);
    CHECK_FALSE(tracker.settled(kResizeSettleMs + 2).has_value());
}

TEST_CASE("a settings change at the same size keeps a pending drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resized(kSmallPreset, 0);
    tracker.resizedBySettings(kSmallPreset, 1);
    CHECK(tracker.settled(kResizeSettleMs) == kSmallPreset);
}

TEST_CASE("a settings change at the same size does not ignore a new drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resizedBySettings(kDefaultWindowSize, 0);
    tracker.resized(kSmallPreset, 1);
    CHECK(tracker.pending() == kSmallPreset);
}

TEST_CASE("a settings change to a new size replaces a pending drag", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resized(kSmallPreset, 0);
    tracker.resizedBySettings(kMediumPreset, 1);
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("host adjustments right after the window shows are not remembered", "[window-sizing]")
{
    constexpr std::uint32_t kOpenedAtMs = 5000;
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.expectSettling(kOpenedAtMs);
    tracker.resized(kSmallPreset, kOpenedAtMs + kResizeSettleMs - 1);
    CHECK_FALSE(tracker.pending().has_value());
}

TEST_CASE("a drag after the window has settled is remembered", "[window-sizing]")
{
    constexpr std::uint32_t kOpenedAtMs = 5000;
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.expectSettling(kOpenedAtMs);
    tracker.resized(kSmallPreset, kOpenedAtMs + kResizeSettleMs);
    CHECK(tracker.pending() == kSmallPreset);
}

TEST_CASE("a drag after a settings change is remembered again", "[window-sizing]")
{
    WindowSizeTracker tracker(kDefaultWindowSize);
    tracker.resizedBySettings(kMediumPreset, 0);
    tracker.resized({.width = 1700, .height = 1000}, kResizeSettleMs);
    CHECK(tracker.settled(2 * kResizeSettleMs) == WindowSize{1700, 1000});
}
