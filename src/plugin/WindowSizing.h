// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct WindowSize
{
    int width = 0;
    int height = 0;

    bool operator==(const WindowSize&) const = default;
};

inline constexpr WindowSize kMinimumWindowSize{.width = 1280, .height = 800};
inline constexpr std::array<WindowSize, 4> kWindowSizePresets{{{.width = 1280, .height = 800},
                                                               {.width = 1440, .height = 900},
                                                               {.width = 1600, .height = 1000},
                                                               {.width = 1920, .height = 1080}}};
inline constexpr std::array kScalePercents{90, 100, 110, 125, 140, 160};
inline constexpr int kDefaultScalePercent = 100;
inline constexpr int kMaxWindowDimension = 16384;

WindowSize minimumWindowSize(int scalePercent);

std::vector<int> offeredScales(WindowSize screen);
std::vector<WindowSize> offeredWindowSizes(int scalePercent, WindowSize screen);

WindowSize openingWindowSize(WindowSize saved, int scalePercent, WindowSize screen);

std::optional<std::size_t> presetIndexOf(WindowSize size);

} // namespace guitarcomposer::plugin
