// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/WindowSizing.h"

#include <algorithm>
#include <cstdint>
#include <iterator>

namespace guitarcomposer::plugin
{

namespace
{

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

std::vector<WindowSize> offeredWindowSizes(const WindowSize screen)
{
    std::vector<WindowSize> sizes;
    std::ranges::copy_if(kWindowSizePresets, std::back_inserter(sizes),
                         [screen](const WindowSize size) { return fits(size, screen); });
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

WindowSize fittedWindowSize(const WindowSize wanted, const WindowSize screen)
{
    return {.width = std::max(std::min(wanted.width, screen.width), kMinimumWindowSize.width),
            .height = std::max(std::min(wanted.height, screen.height), kMinimumWindowSize.height)};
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
