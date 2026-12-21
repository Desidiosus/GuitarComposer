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
constexpr auto kLowField = fieldAt(600, 400);
constexpr std::int32_t kErrorWidth = 280;

PopupRect placeError(const PopupRect field, const PopupEdge edge = PopupEdge::Left)
{
    constexpr std::int32_t kMargin = Metrics::kPopupWindowMargin;
    constexpr PopupRect kInsideWindow{
        .x = kMargin, .y = kMargin, .width = kWindow.width - 2 * kMargin, .height = kWindow.height - 2 * kMargin};
    return placeUnderField(field, kErrorWidth, Metrics::kErrorPopupHeight, edge, Metrics::kErrorPopupGap,
                           kInsideWindow);
}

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

TEST_CASE("a popup without space below opens above its field", "[popup]")
{
    const auto low = fieldAt(600, 700);
    const auto popup = place(low, PopupEdge::Left);
    CHECK(popup.y + popup.height == low.y - Metrics::kFieldPopupGap);
}

TEST_CASE("a popup with space on neither side stays under its field", "[popup]")
{
    CHECK(place(kField, PopupEdge::Left, kWindow.height).y == kUnderField);
}

TEST_CASE("a popup is pushed sideways to stay inside the window", "[popup]")
{
    const auto pushedLeft = place(fieldAt(1150, 100), PopupEdge::Left);
    CHECK(pushedLeft.x + pushedLeft.width == kWindow.width);
    CHECK(place(fieldAt(10, 100), PopupEdge::Right).x == kWindow.x);
}

TEST_CASE("an error popup opens a small gap under its field", "[popup]")
{
    CHECK(placeError(kField) == PopupRect{.x = kField.x,
                                          .y = kField.y + kFieldHeight + Metrics::kErrorPopupGap,
                                          .width = kErrorWidth,
                                          .height = Metrics::kErrorPopupHeight});
}

TEST_CASE("an error popup keeps a margin from the sides of the window", "[popup]")
{
    const auto pushedLeft = placeError(fieldAt(1150, 100));
    CHECK(pushedLeft.x + pushedLeft.width == kWindow.width - Metrics::kPopupWindowMargin);
    CHECK(placeError(fieldAt(2, 100)).x == Metrics::kPopupWindowMargin);
}

TEST_CASE("an error popup opens above when only the margin is left below", "[popup]")
{
    const auto low =
        fieldAt(600, kWindow.height - kFieldHeight - Metrics::kErrorPopupGap - Metrics::kErrorPopupHeight - 1);
    const auto popup = placeError(low);
    CHECK(popup.y + popup.height == low.y - Metrics::kErrorPopupGap);
}

TEST_CASE("an import message opens under the section panel", "[popup]")
{
    constexpr PopupRect kPanel{.x = Metrics::kPopupWindowMargin, .y = 353, .width = 1260, .height = 190};
    const auto popup = placeError(kPanel);
    CHECK(popup.x == kPanel.x);
    CHECK(popup.y == kPanel.y + kPanel.height + Metrics::kErrorPopupGap);
}

TEST_CASE("an arrow starts near the left of a popup lined up with its field", "[popup]")
{
    CHECK(arrowTowards(kField, placeError(kField), Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart) ==
          PopupArrow{.x = Metrics::kPopupArrowStart, .pointsDown = false});
}

TEST_CASE("an arrow points down from a popup above its field", "[popup]")
{
    const auto low = fieldAt(600, 760);
    CHECK(arrowTowards(low, placeError(low), Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart).pointsDown);
}

TEST_CASE("a pushed-in popup has its arrow under the middle of the field", "[popup]")
{
    const auto field = fieldAt(1100, 100);
    const auto popup = placeError(field);
    const auto arrow = arrowTowards(field, popup, Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart);
    CHECK(popup.x + arrow.x + Metrics::kPopupArrowWidth / 2 == field.x + kFieldWidth / 2);
}

TEST_CASE("an arrow stays clear of the popup's corners", "[popup]")
{
    const auto edgeField = fieldAt(kWindow.width - kFieldWidth / 4, 100);
    const auto popup = placeError(edgeField);
    const auto arrow = arrowTowards(edgeField, popup, Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart);
    CHECK(arrow.x + Metrics::kPopupArrowWidth == popup.width - Metrics::kPopupArrowStart);
}

TEST_CASE("a right-lined error popup has its arrow under the field's middle", "[popup]")
{
    const auto popup = placeError(kField, PopupEdge::Right);
    const auto arrow = arrowTowards(kField, popup, Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart);
    CHECK(popup.x + arrow.x + Metrics::kPopupArrowWidth / 2 == kField.x + kFieldWidth / 2);
}

TEST_CASE("a popup over its field is centred above it", "[popup]")
{
    const auto popup = placeOverField(kLowField, kPopupWidth, kPopupHeight, Metrics::kPopupArrowHeight, kWindow);
    CHECK(popup.x + kPopupWidth / 2 == kLowField.x + kFieldWidth / 2);
    CHECK(popup.y + kPopupHeight == kLowField.y - Metrics::kPopupArrowHeight);
}

TEST_CASE("a popup over a field near the top opens under it", "[popup]")
{
    const auto popup = placeOverField(kField, kPopupWidth, kField.y, Metrics::kPopupArrowHeight, kWindow);
    CHECK(popup.y == kField.y + kFieldHeight + Metrics::kPopupArrowHeight);
}

TEST_CASE("a popup over its field has its arrow pointing down at the field's middle", "[popup]")
{
    const auto popup = placeOverField(kLowField, kPopupWidth, kPopupHeight, Metrics::kPopupArrowHeight, kWindow);
    const auto arrow = arrowTowards(kLowField, popup, Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart);
    CHECK(arrow.pointsDown);
    CHECK(popup.x + arrow.x + Metrics::kPopupArrowWidth / 2 == kLowField.x + kFieldWidth / 2);
}
