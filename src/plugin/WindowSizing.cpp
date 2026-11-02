// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/WindowSizing.h"

#include <algorithm>
#include <iterator>

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kWholePercent = 100;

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

std::vector<WindowSize> offeredWindowSizes(const int scalePercent, const WindowSize screen)
{
    const auto minimum = minimumWindowSize(scalePercent);
    std::vector<WindowSize> sizes;
    std::ranges::copy_if(kWindowSizePresets, std::back_inserter(sizes),
                         [&](const WindowSize size) { return fits(minimum, size) && fits(size, screen); });
    return sizes;
}

WindowSize openingWindowSize(const WindowSize saved, const int scalePercent, const WindowSize screen)
{
    const auto [minWidth, minHeight] = minimumWindowSize(scalePercent);
    return {.width = std::max(std::min(saved.width, screen.width), minWidth),
            .height = std::max(std::min(saved.height, screen.height), minHeight)};
}

std::optional<std::size_t> presetIndexOf(const WindowSize size)
{
    const auto found = std::ranges::find(kWindowSizePresets, size);
    if (found == kWindowSizePresets.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(std::distance(kWindowSizePresets.begin(), found));
}

} // namespace guitarcomposer::plugin
