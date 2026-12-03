// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct CardGridSizes
{
    std::int32_t minCardWidth = 0;
    std::int32_t cardHeight = 0;
    std::int32_t gap = 0;
    std::int32_t headingHeight = 0;
};

struct GridRect
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;

    [[nodiscard]] std::int32_t right() const { return x + width; }

    [[nodiscard]] bool contains(const std::int32_t px, const std::int32_t py) const
    {
        return px >= x && px < right() && py >= y && py < y + height;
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
                               const bool withHeadings, const CardGridSizes& sizes)
{
    const std::int32_t columns = std::max(1, (width + sizes.gap) / (sizes.minCardWidth + sizes.gap));
    const std::int32_t cardsWidth = width - (columns - 1) * sizes.gap;
    const auto cardLeft = [&](const std::int32_t column) { return column * sizes.gap + column * cardsWidth / columns; };

    CardGrid grid;
    std::int32_t y = 0;
    std::size_t nextCard = 0;
    for (std::size_t section = 0; section < sectionSizes.size(); ++section)
    {
        if (withHeadings)
        {
            grid.items.push_back({.bounds = {.x = 0, .y = y, .width = width, .height = sizes.headingHeight},
                                  .card = std::nullopt,
                                  .heading = section});
            y += sizes.headingHeight + sizes.gap;
        }
        for (std::size_t i = 0; i < sectionSizes[section]; ++i)
        {
            const auto column = static_cast<std::int32_t>(i) % columns;
            const auto row = static_cast<std::int32_t>(i) / columns;
            const auto left = cardLeft(column);
            grid.items.push_back({.bounds = {.x = left,
                                             .y = y + row * (sizes.cardHeight + sizes.gap),
                                             .width = cardLeft(column + 1) - sizes.gap - left,
                                             .height = sizes.cardHeight},
                                  .card = nextCard++,
                                  .heading = std::nullopt});
        }
        const auto rows = (static_cast<std::int32_t>(sectionSizes[section]) + columns - 1) / columns;
        y += rows * (sizes.cardHeight + sizes.gap);
    }
    grid.height = grid.items.empty() ? 0 : y - sizes.gap;
    return grid;
}

inline const GridItem* cardItemAt(const CardGrid& grid, const std::int32_t x, const std::int32_t y)
{
    const auto found =
        std::ranges::find_if(grid.items, [&](const GridItem& item) { return item.card && item.bounds.contains(x, y); });
    return found == grid.items.end() ? nullptr : &*found;
}

inline GridRect starBounds(const GridRect& card, const std::int32_t size, const std::int32_t inset)
{
    return {.x = card.right() - inset - size, .y = card.y + inset, .width = size, .height = size};
}

} // namespace guitarcomposer::plugin
