// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/PopupPlacement.h"

#include "plugin/ui/Metrics.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::plugin;

namespace
{

constexpr std::int32_t kPopupWidth = 300;
constexpr std::int32_t kPopupHeight = 200;
constexpr std::int32_t kFieldWidth = 120;
constexpr std::int32_t kFieldHeight = 26;
constexpr PopupRect kWindow{.x = 0, .y = 0, .width = 1280, .height = 800};

constexpr PopupRect fieldAt(const std::int32_t x, const std::int32_t y)
{
    return {.x = x, .y = y, .width = kFieldWidth, .height = kFieldHeight};
}

PopupRect place(const PopupRect field, const PopupEdge edge, const std::int32_t height = kPopupHeight)
{
    return placeUnderField(field, kPopupWidth, height, edge, Metrics::kFieldPopupGap, kWindow);
}

constexpr auto kField = fieldAt(600, 100);
constexpr std::int32_t kUnderField = kField.y + kFieldHeight + Metrics::kFieldPopupGap;

} // namespace

TEST_CASE("a popup opens under its field with the left edges lined up", "[popup]")
{
    CHECK(place(kField, PopupEdge::Left) ==
          PopupRect{.x = kField.x, .y = kUnderField, .width = kPopupWidth, .height = kPopupHeight});
}

TEST_CASE("a popup can line up with the right edge of its field", "[popup]")
{
    const auto popup = place(kField, PopupEdge::Right);
    CHECK(popup.x + popup.width == kField.x + kFieldWidth);
    CHECK(popup.y == kUnderField);
}

TEST_CASE("a popup without room below opens above its field", "[popup]")
{
    const auto low = fieldAt(600, 700);
    const auto popup = place(low, PopupEdge::Left);
    CHECK(popup.y + popup.height == low.y - Metrics::kFieldPopupGap);
}

TEST_CASE("a popup with room on neither side stays under its field", "[popup]")
{
    CHECK(place(kField, PopupEdge::Left, kWindow.height).y == kUnderField);
}

TEST_CASE("a popup is pushed sideways to stay inside the window", "[popup]")
{
    const auto pushedLeft = place(fieldAt(1150, 100), PopupEdge::Left);
    CHECK(pushedLeft.x + pushedLeft.width == kWindow.width);
    CHECK(place(fieldAt(10, 100), PopupEdge::Right).x == kWindow.x);
}
