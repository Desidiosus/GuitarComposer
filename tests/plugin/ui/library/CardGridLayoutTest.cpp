// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/CardGridLayout.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

namespace
{
constexpr std::int32_t kWideWidth = 700;
constexpr std::int32_t kWideColumns = 4;
constexpr std::int32_t kNarrowWidth = 100;
constexpr std::size_t kTenCards = 10;
constexpr std::size_t kFiveCards = 5;
constexpr std::size_t kThreeCards = 3;
} // namespace

TEST_CASE("cards fill rows by width", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kWideWidth, {kTenCards}, false);
    REQUIRE(items.size() == kTenCards);
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const auto& item = items[i];
        CHECK(item.card == i);
        CHECK(item.bounds.width == kCardWidth);
        CHECK(item.bounds.height == kCardHeight);
        CHECK(item.bounds.x == static_cast<std::int32_t>(i % kWideColumns) * (kCardWidth + kCardGap));
        CHECK(item.bounds.y == static_cast<std::int32_t>(i / kWideColumns) * (kCardHeight + kCardGap));
    }
    constexpr std::int32_t kRows = 3;
    CHECK(height == kRows * kCardHeight + (kRows - 1) * kCardGap);
}

TEST_CASE("headings sit above their section", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kWideWidth, {kFiveCards, kThreeCards}, true);
    REQUIRE(items.size() == 2 + kFiveCards + kThreeCards);

    CHECK(items[0].heading == 0);
    CHECK(items[0].bounds == GridRect{0, 0, kWideWidth, kSectionHeadingHeight});
    CHECK(items[1].bounds.y == kSectionHeadingHeight + kCardGap);

    constexpr std::size_t kSecondHeading = 1 + kFiveCards;
    REQUIRE(items[kSecondHeading].heading == 1);
    constexpr std::int32_t kFirstSectionBottom = kSectionHeadingHeight + kCardGap + 2 * kCardHeight + kCardGap;
    CHECK(items[kSecondHeading].bounds.y == kFirstSectionBottom + kCardGap);
    CHECK(items[kSecondHeading + 1].card == kFiveCards);
    CHECK(height == items.back().bounds.y + kCardHeight);
}

TEST_CASE("a click finds the card under it", "[card-grid]")
{
    const auto grid = layoutCardGrid(kWideWidth, {kTenCards}, false);
    CHECK(cardItemAt(grid, 1, 1)->card == 0);
    CHECK(cardItemAt(grid, kCardWidth + kCardGap + 5, 5)->card == 1);
    CHECK(cardItemAt(grid, 5, kCardHeight + kCardGap + 5)->card == kWideColumns);
}

TEST_CASE("a click in a gap finds no card", "[card-grid]")
{
    const auto grid = layoutCardGrid(kWideWidth, {kTenCards}, false);
    CHECK(cardItemAt(grid, kCardWidth + 1, 5) == nullptr);
    CHECK(cardItemAt(grid, 5, kCardHeight + 1) == nullptr);
    CHECK(cardItemAt(grid, kWideWidth + 10, 5) == nullptr);
}

TEST_CASE("headings are not cards", "[card-grid]")
{
    const auto grid = layoutCardGrid(kWideWidth, {kThreeCards}, true);
    CHECK(cardItemAt(grid, 5, 5) == nullptr);
}

TEST_CASE("the star sits in the card's top right corner", "[card-grid]")
{
    constexpr GridRect kCard{.x = 20, .y = 30, .width = kCardWidth, .height = kCardHeight};
    const GridRect star = starBounds(kCard);
    CHECK(star.width == kStarSize);
    CHECK(star.height == kStarSize);
    CHECK(star.x + star.width == kCard.x + kCard.width - kCardGap / 2);
    CHECK(star.y == kCard.y + kCardGap / 2);
    CHECK(star.contains(star.x, star.y));
    CHECK_FALSE(star.contains(star.x + star.width, star.y));
}

TEST_CASE("a narrow grid still shows one column", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kNarrowWidth, {kThreeCards}, false);
    REQUIRE(items.size() == kThreeCards);
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        CHECK(items[i].bounds.x == 0);
        CHECK(items[i].bounds.y == static_cast<std::int32_t>(i) * (kCardHeight + kCardGap));
    }
}
