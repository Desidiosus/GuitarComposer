// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/WindowSizing.h"

#include "plugin/settings/UserSettings.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>

namespace guitarcomposer::plugin
{

namespace
{

struct FontMinimum
{
    std::int32_t fontPercent = 0;
    WindowSize size;
};

// The smallest 16:10 sizes that show Session with four scale rows and the status bar on a six-string tuning.
constexpr std::array<FontMinimum, 5> kFontMinimums{{{.fontPercent = 90, .size = {.width = 1176, .height = 735}},
                                                    {.fontPercent = 100, .size = kDefaultWindowSize},
                                                    {.fontPercent = 110, .size = {.width = 1392, .height = 870}},
                                                    {.fontPercent = 125, .size = {.width = 1528, .height = 955}},
                                                    {.fontPercent = 150, .size = {.width = 1776, .height = 1110}}}};

static_assert(std::ranges::equal(kFontMinimums, kFontPercents, {}, &FontMinimum::fontPercent));

bool fits(const WindowSize inner, const WindowSize outer)
{
    return inner.width <= outer.width && inner.height <= outer.height;
}

std::int64_t squaredDistance(const WindowSize from, const WindowSize to)
{
    const std::int64_t width = to.width - from.width;
    const std::int64_t height = to.height - from.height;
    return width * width + height * height;
}

} // namespace

WindowSize minimumWindowSize(const std::int32_t fontPercent)
{
    const auto found = std::ranges::find(kFontMinimums, fontPercent, &FontMinimum::fontPercent);
    return found == kFontMinimums.end() ? kDefaultWindowSize : found->size;
}

std::vector<WindowSize> offeredWindowSizes(const WindowSize minimum, const WindowSize screen)
{
    std::vector<WindowSize> sizes;
    std::ranges::copy_if(kWindowSizePresets, std::back_inserter(sizes), [minimum, screen](const WindowSize size)
                         { return fits(minimum, size) && fits(size, screen); });
    return sizes;
}

std::optional<WindowSize> nearestWindowSize(const WindowSize size, const std::vector<WindowSize>& offered)
{
    if (offered.empty())
    {
        return std::nullopt;
    }
    return std::ranges::min(offered, {}, [size](const WindowSize preset) { return squaredDistance(size, preset); });
}

WindowSize fittedWindowSize(const WindowSize wanted, const WindowSize minimum, const WindowSize screen)
{
    return {.width = std::max(std::min(wanted.width, screen.width), minimum.width),
            .height = std::max(std::min(wanted.height, screen.height), minimum.height)};
}

std::string windowSizeLabel(const WindowSize size)
{
    return std::to_string(size.width) + " \u00d7 " + std::to_string(size.height);
}

bool WindowSizeTracker::sizeChanged(const WindowSize size)
{
    if (size == lastSeen_)
    {
        return false;
    }
    lastSeen_ = size;
    return true;
}

void WindowSizeTracker::resized(const WindowSize size, const std::uint32_t nowMs)
{
    if (!sizeChanged(size))
    {
        return;
    }
    if (settlingFromMs_ && nowMs - *settlingFromMs_ < kResizeSettleMs)
    {
        return;
    }
    changedAtMs_ = nowMs;
}

void WindowSizeTracker::resizedBySettings(const WindowSize size, const std::uint32_t nowMs)
{
    if (!sizeChanged(size))
    {
        return;
    }
    changedAtMs_.reset();
    expectSettling(nowMs);
}

void WindowSizeTracker::expectSettling(const std::uint32_t nowMs)
{
    settlingFromMs_ = nowMs;
}

std::optional<WindowSize> WindowSizeTracker::settled(const std::uint32_t nowMs)
{
    if (!changedAtMs_ || nowMs - *changedAtMs_ < kResizeSettleMs)
    {
        return std::nullopt;
    }
    changedAtMs_.reset();
    return lastSeen_;
}

std::optional<WindowSize> WindowSizeTracker::pending() const
{
    return changedAtMs_ ? std::optional(lastSeen_) : std::nullopt;
}

} // namespace guitarcomposer::plugin
