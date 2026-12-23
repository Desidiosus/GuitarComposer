// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/TabRowLayout.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <vector>

using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr float kGap = 2.0f;
constexpr float kAddTabWidth = 40.0f;
constexpr float kWideRow = 1000.0f;
constexpr double kTolerance = 1e-4;
constexpr float kFieldMinWidth = 96.0f;
constexpr float kFieldInset = 2.0f;

} // namespace

TEST_CASE("tabs sit side by side with the gap between them", "[tab-row-layout]")
{
    const std::vector widths{80.0f, 100.0f};

    const auto layout = layoutTabRow(widths, kAddTabWidth, kGap, kWideRow);

    REQUIRE(layout.tabLefts.size() == 2);
    CHECK_THAT(layout.tabLefts[0], WithinAbs(0.0, kTolerance));
    CHECK_THAT(layout.tabLefts[1], WithinAbs(82.0, kTolerance));
    CHECK_THAT(layout.stripWidth, WithinAbs(182.0, kTolerance));
    CHECK_THAT(layout.viewWidth, WithinAbs(182.0, kTolerance));
}

TEST_CASE("the add tab follows the last tab when all fit", "[tab-row-layout]")
{
    const std::vector widths{80.0f, 100.0f};

    CHECK_THAT(layoutTabRow(widths, kAddTabWidth, kGap, kWideRow).addTabLeft, WithinAbs(184.0, kTolerance));
}

TEST_CASE("the add tab is pinned at the right end when tabs overflow", "[tab-row-layout]")
{
    constexpr float kNarrowRow = 600.0f;
    const std::vector widths(10, 150.0f);

    const auto layout = layoutTabRow(widths, kAddTabWidth, kGap, kNarrowRow);

    CHECK_THAT(layout.addTabLeft, WithinAbs(560.0, kTolerance));
    CHECK_THAT(layout.viewWidth, WithinAbs(558.0, kTolerance));
}

TEST_CASE("a renamed tab grows to fit the shortest name field", "[tab-row-layout]")
{
    constexpr float kShortTabWidth = 64.0f;

    CHECK_THAT(renamedTabWidth(kShortTabWidth, kFieldMinWidth, kFieldInset), WithinAbs(100.0, kTolerance));
}

TEST_CASE("a renamed tab wider than the name field keeps its width", "[tab-row-layout]")
{
    constexpr float kLongTabWidth = 160.0f;

    CHECK_THAT(renamedTabWidth(kLongTabWidth, kFieldMinWidth, kFieldInset), WithinAbs(160.0, kTolerance));
}
