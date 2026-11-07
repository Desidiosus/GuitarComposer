// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr std::int32_t kCardWidth = 156;
inline constexpr std::int32_t kCardHeight = 185;
inline constexpr std::int32_t kCardGap = 8;
inline constexpr std::int32_t kSectionHeadingHeight = 24;
inline constexpr std::int32_t kStarSize = 18;

struct GridRect
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;

    [[nodiscard]] bool contains(const std::int32_t px, const std::int32_t py) const
    {
        return px >= x && px < x + width && py >= y && py < y + height;
    }

    bool operator==(const GridRect&) const = default;
};

struct GridItem
{
    GridRect bounds;
    std::optional<std::size_t> card;
    std::optional<std::size_t> heading;
};

struct CardGrid
{
    std::vector<GridItem> items;
    std::int32_t height = 0;
};

inline CardGrid layoutCardGrid(const std::int32_t width, const std::vector<std::size_t>& sectionSizes,
                               const bool withHeadings)
{
    const std::int32_t columns = std::max(1, (width + kCardGap) / (kCardWidth + kCardGap));
    CardGrid grid;
    std::int32_t y = 0;
    std::size_t nextCard = 0;
    for (std::size_t section = 0; section < sectionSizes.size(); ++section)
    {
        if (withHeadings)
        {
            grid.items.push_back({.bounds = {.x = 0, .y = y, .width = width, .height = kSectionHeadingHeight},
                                  .card = std::nullopt,
                                  .heading = section});
            y += kSectionHeadingHeight + kCardGap;
        }
        for (std::size_t i = 0; i < sectionSizes[section]; ++i)
        {
            const auto column = static_cast<std::int32_t>(i) % columns;
            const auto row = static_cast<std::int32_t>(i) / columns;
            grid.items.push_back({.bounds = {.x = column * (kCardWidth + kCardGap),
                                             .y = y + row * (kCardHeight + kCardGap),
                                             .width = kCardWidth,
                                             .height = kCardHeight},
                                  .card = nextCard++,
                                  .heading = std::nullopt});
        }
        const auto rows = (static_cast<std::int32_t>(sectionSizes[section]) + columns - 1) / columns;
        y += rows * (kCardHeight + kCardGap);
    }
    grid.height = grid.items.empty() ? 0 : y - kCardGap;
    return grid;
}

inline const GridItem* cardItemAt(const CardGrid& grid, const std::int32_t x, const std::int32_t y)
{
    const auto found =
        std::ranges::find_if(grid.items, [&](const GridItem& item) { return item.card && item.bounds.contains(x, y); });
    return found == grid.items.end() ? nullptr : &*found;
}

inline GridRect starBounds(const GridRect& card)
{
    constexpr std::int32_t kInset = kCardGap / 2;
    return {
        .x = card.x + card.width - kInset - kStarSize, .y = card.y + kInset, .width = kStarSize, .height = kStarSize};
}

} // namespace guitarcomposer::plugin
