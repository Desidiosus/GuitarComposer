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

TEST_CASE("a notch starts near the left of a popup lined up with its field", "[popup]")
{
    CHECK(notchTowards(kField, placeError(kField), Metrics::kNotchWidth, Metrics::kNotchStart) ==
          PopupNotch{.x = Metrics::kNotchStart, .pointsDown = false});
}

TEST_CASE("a notch points down from a popup above its field", "[popup]")
{
    const auto low = fieldAt(600, 760);
    CHECK(notchTowards(low, placeError(low), Metrics::kNotchWidth, Metrics::kNotchStart).pointsDown);
}

TEST_CASE("a pushed-in popup has its notch under the middle of the field", "[popup]")
{
    const auto field = fieldAt(1100, 100);
    const auto popup = placeError(field);
    const auto notch = notchTowards(field, popup, Metrics::kNotchWidth, Metrics::kNotchStart);
    CHECK(popup.x + notch.x + Metrics::kNotchWidth / 2 == field.x + kFieldWidth / 2);
}

TEST_CASE("a notch stays clear of the popup's corners", "[popup]")
{
    const auto edgeField = fieldAt(kWindow.width - kFieldWidth / 4, 100);
    const auto popup = placeError(edgeField);
    const auto notch = notchTowards(edgeField, popup, Metrics::kNotchWidth, Metrics::kNotchStart);
    CHECK(notch.x + Metrics::kNotchWidth == popup.width - Metrics::kNotchStart);
}

TEST_CASE("a right-lined error popup has its notch under the field's middle", "[popup]")
{
    const auto popup = placeError(kField, PopupEdge::Right);
    const auto notch = notchTowards(kField, popup, Metrics::kNotchWidth, Metrics::kNotchStart);
    CHECK(popup.x + notch.x + Metrics::kNotchWidth / 2 == kField.x + kFieldWidth / 2);
}
