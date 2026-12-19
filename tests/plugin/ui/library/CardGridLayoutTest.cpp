// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/CardGridLayout.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

namespace
{
constexpr std::int32_t kMinCardWidth = 156;
constexpr std::int32_t kCardHeight = 165;
constexpr std::int32_t kGap = 8;
constexpr std::int32_t kHeadingHeight = 24;
constexpr CardGridSizes kSizes{
    .minCardWidth = kMinCardWidth, .cardHeight = kCardHeight, .gap = kGap, .headingHeight = kHeadingHeight};

constexpr std::int32_t kSixColumnWidth = 988;
constexpr std::int32_t kSixColumnCardWidth = 158;
constexpr std::int32_t kSixColumns = 6;
constexpr std::int32_t kUnevenWidth = 993;
constexpr std::int32_t kWideWidth = 1658;
constexpr std::int32_t kWideColumns = 10;
constexpr std::int32_t kNarrowWidth = 100;
constexpr std::size_t kTwelveCards = 12;
constexpr std::size_t kTenCards = 10;
constexpr std::size_t kFiveCards = 5;
constexpr std::size_t kThreeCards = 3;
} // namespace

TEST_CASE("cards share the width of the grid", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kSixColumnWidth, {kTwelveCards}, false, kSizes);
    REQUIRE(items.size() == kTwelveCards);
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const auto& item = items[i];
        CHECK(item.card == i);
        CHECK(item.bounds.width == kSixColumnCardWidth);
        CHECK(item.bounds.height == kCardHeight);
        CHECK(item.bounds.x == static_cast<std::int32_t>(i % kSixColumns) * (kSixColumnCardWidth + kGap));
        CHECK(item.bounds.y == static_cast<std::int32_t>(i / kSixColumns) * (kCardHeight + kGap));
    }
    CHECK(items[kSixColumns - 1].bounds.right() == kSixColumnWidth);
    CHECK(height == 2 * kCardHeight + kGap);
}

TEST_CASE("a width that doesn't divide evenly still fills the row", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kUnevenWidth, {kSixColumns}, false, kSizes);
    REQUIRE(items.size() == kSixColumns);
    for (std::size_t i = 1; i < items.size(); ++i)
    {
        CHECK(items[i].bounds.x == items[i - 1].bounds.right() + kGap);
        CHECK(items[i].bounds.width - items[0].bounds.width <= 1);
    }
    CHECK(items.back().bounds.right() == kUnevenWidth);
}

TEST_CASE("the widest card width matches the widest laid out card", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kUnevenWidth, {kSixColumns}, false, kSizes);
    CHECK(std::ranges::max(items, {}, [](const GridItem& item) { return item.bounds.width; }).bounds.width ==
          widestCardWidth(kUnevenWidth, kSizes));
}

TEST_CASE("a wider grid gets more columns of at least the minimum width", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kWideWidth, {kTwelveCards}, false, kSizes);
    CHECK(items[kWideColumns - 1].bounds.y == 0);
    CHECK(items[kWideColumns].bounds.y == kCardHeight + kGap);
    CHECK(items[kWideColumns - 1].bounds.right() == kWideWidth);
    for (const auto& item : items)
    {
        CHECK(item.bounds.width >= kMinCardWidth);
    }
}

TEST_CASE("headings sit above their section", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kSixColumnWidth, {kTenCards, kThreeCards}, true, kSizes);
    REQUIRE(items.size() == 2 + kTenCards + kThreeCards);

    CHECK(items[0].heading == 0);
    CHECK(items[0].bounds == GridRect{0, 0, kSixColumnWidth, kHeadingHeight});
    CHECK(items[1].bounds.y == kHeadingHeight + kGap);

    constexpr std::size_t kSecondHeading = 1 + kTenCards;
    REQUIRE(items[kSecondHeading].heading == 1);
    constexpr std::int32_t kFirstSectionBottom = kHeadingHeight + kGap + 2 * kCardHeight + kGap;
    CHECK(items[kSecondHeading].bounds.y == kFirstSectionBottom + kGap);
    CHECK(items[kSecondHeading + 1].card == kTenCards);
    CHECK(height == items.back().bounds.y + kCardHeight);
}

TEST_CASE("a click finds the card under it", "[card-grid]")
{
    const auto grid = layoutCardGrid(kSixColumnWidth, {kTwelveCards}, false, kSizes);
    CHECK(cardItemAt(grid, 1, 1)->card == 0);
    CHECK(cardItemAt(grid, kSixColumnCardWidth + kGap + 5, 5)->card == 1);
    CHECK(cardItemAt(grid, 5, kCardHeight + kGap + 5)->card == kSixColumns);
}

TEST_CASE("a click in a gap finds no card", "[card-grid]")
{
    const auto grid = layoutCardGrid(kSixColumnWidth, {kTwelveCards}, false, kSizes);
    CHECK(cardItemAt(grid, kSixColumnCardWidth + 1, 5) == nullptr);
    CHECK(cardItemAt(grid, 5, kCardHeight + 1) == nullptr);
    CHECK(cardItemAt(grid, kSixColumnWidth + 10, 5) == nullptr);
}

TEST_CASE("headings are not cards", "[card-grid]")
{
    const auto grid = layoutCardGrid(kSixColumnWidth, {kFiveCards}, true, kSizes);
    CHECK(cardItemAt(grid, 5, 5) == nullptr);
}

TEST_CASE("the star sits in the card's top right corner", "[card-grid]")
{
    constexpr std::int32_t kStarSize = 24;
    constexpr std::int32_t kInset = 4;
    constexpr GridRect kCard{.x = 20, .y = 30, .width = kSixColumnCardWidth, .height = kCardHeight};
    const GridRect star = starBounds(kCard, kStarSize, kInset);
    CHECK(star.width == kStarSize);
    CHECK(star.height == kStarSize);
    CHECK(star.right() == kCard.right() - kInset);
    CHECK(star.y == kCard.y + kInset);
}

TEST_CASE("a narrow grid shows one column as wide as the grid", "[card-grid]")
{
    const auto [items, height] = layoutCardGrid(kNarrowWidth, {kThreeCards}, false, kSizes);
    REQUIRE(items.size() == kThreeCards);
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        CHECK(items[i].bounds.x == 0);
        CHECK(items[i].bounds.width == kNarrowWidth);
        CHECK(items[i].bounds.y == static_cast<std::int32_t>(i) * (kCardHeight + kGap));
    }
}
