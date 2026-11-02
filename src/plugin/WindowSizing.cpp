// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/WindowSizing.h"

#include <algorithm>
#include <iterator>

namespace guitarcomposer::plugin
{

namespace
{

int scaledUp(const int dimension, const int percent)
{
    return (dimension * percent + kWholePercent - 1) / kWholePercent;
}

bool fits(const WindowSize inner, const WindowSize outer)
{
    return inner.width <= outer.width && inner.height <= outer.height;
}

} // namespace

WindowSize minimumWindowSize(const int scalePercent)
{
    return {.width = scaledUp(kMinimumWindowSize.width, scalePercent),
            .height = scaledUp(kMinimumWindowSize.height, scalePercent)};
}

std::vector<int> offeredScales(const WindowSize screen)
{
    std::vector<int> scales;
    std::ranges::copy_if(kScalePercents, std::back_inserter(scales),
                         [screen](const int percent) { return fits(minimumWindowSize(percent), screen); });
    if (scales.empty())
    {
        scales.push_back(kScalePercents.front());
    }
    return scales;
}

std::vector<WindowSize> offeredWindowSizes(const WindowSize screen)
{
    std::vector<WindowSize> sizes;
    std::ranges::copy_if(kWindowSizePresets, std::back_inserter(sizes),
                         [screen](const WindowSize size) { return fits(size, screen); });
    return sizes;
}

WindowSize fittedWindowSize(const WindowSize wanted, const int scalePercent, const WindowSize screen)
{
    const auto [minWidth, minHeight] = minimumWindowSize(scalePercent);
    return {.width = std::max(std::min(wanted.width, screen.width), minWidth),
            .height = std::max(std::min(wanted.height, screen.height), minHeight)};
}

WindowSize rescaledWindowSize(const WindowSize size, const int fromPercent, const int toPercent,
                              const WindowSize screen)
{
    const auto rescaled = [=](const int dimension)
    { return (dimension * toPercent + fromPercent / 2) / fromPercent; };
    return fittedWindowSize({.width = rescaled(size.width), .height = rescaled(size.height)}, toPercent,
                            screen);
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
