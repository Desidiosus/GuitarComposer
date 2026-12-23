// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/guitar/FretboardLayout.h"

#include "engine/guitar/instrument/Tuning.h"
#include "engine/guitar/shapes/Shape.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinRel;

namespace
{

constexpr float kAvailable = 1220.0f;
constexpr float kNut = 34.0f;
constexpr float kMinFret = 30.0f;
constexpr std::int32_t kFullNeck = 24;
constexpr std::int32_t kStandardNeck = 22;
constexpr std::int32_t kCapo = 3;
constexpr float kLayoutTolerance = 0.001f;

FretboardLayout layoutOf(const NeckSetup& neck, const float available = kAvailable)
{
    return layoutFretboard(neck, available, kNut, kMinFret);
}

const FretColumn& columnOf(const FretboardLayout& layout, const std::int32_t fret)
{
    const auto found = std::ranges::find(layout.columns, fret, &FretColumn::fret);
    REQUIRE(found != layout.columns.end());
    return *found;
}

float centreOf(const FretColumn& column)
{
    return column.left + column.width / 2.0f;
}

float fretWidthSum(const FretboardLayout& layout)
{
    float sum = 0.0f;
    for (const auto& column : layout.columns)
    {
        if (!column.isNut)
        {
            sum += column.width;
        }
    }
    return sum;
}

} // namespace

TEST_CASE("realistic frets narrow by the real ratio up the neck", "[fretboard-layout]")
{
    const auto layout = layoutOf({.highestFret = kFullNeck, .spacing = FretSpacing::Realistic});
    CHECK_THAT(columnOf(layout, 1).width / columnOf(layout, kFullNeck).width,
               WithinRel(std::pow(2.0f, 23.0f / 12.0f), kLayoutTolerance));
}

TEST_CASE("gentle frets narrow by half the real taper", "[fretboard-layout]")
{
    CHECK(NeckSetup{}.spacing == FretSpacing::Gentle);
    const auto layout = layoutOf({.highestFret = kFullNeck, .spacing = FretSpacing::Gentle});
    CHECK_THAT(columnOf(layout, 1).width / columnOf(layout, kFullNeck).width,
               WithinRel(std::pow(2.0f, 23.0f / 24.0f), kLayoutTolerance));
}

TEST_CASE("even frets all have the same width", "[fretboard-layout]")
{
    const auto layout = layoutOf({.highestFret = kFullNeck, .spacing = FretSpacing::Even});
    for (std::int32_t fret = 1; fret <= kFullNeck; ++fret)
    {
        CHECK_THAT(columnOf(layout, fret).width, WithinRel((kAvailable - kNut) / kFullNeck, kLayoutTolerance));
    }
}

TEST_CASE("frets fill the width after the nut column", "[fretboard-layout]")
{
    const auto layout = layoutOf({.highestFret = kFullNeck});
    CHECK_THAT(fretWidthSum(layout), WithinRel(kAvailable - kNut, kLayoutTolerance));
    CHECK_THAT(layout.width, WithinRel(kAvailable, kLayoutTolerance));
    CHECK_THAT(columnOf(layout, 0).width, WithinRel(kNut, kLayoutTolerance));
}

TEST_CASE("capo as nut hides the frets behind the capo", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kCapo, .highestFret = kStandardNeck, .capoLook = CapoLook::Nut});
    REQUIRE(layout.columns.size() == 20);
    CHECK(layout.columns.front().fret == kCapo);
    CHECK(layout.columns.front().isNut);
    CHECK(layout.columns.front().label == "Capo 3");
    CHECK(layout.columns[1].fret == 4);
    CHECK(layout.columns[1].label == "1");
    CHECK(layout.columns.back().fret == kStandardNeck);
    CHECK(layout.columns.back().label == "19");
    CHECK(layout.columns.front().isCapoFret);
}

TEST_CASE("capo as nut keeps inlays on the real frets", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kCapo, .highestFret = kStandardNeck, .capoLook = CapoLook::Nut});
    CHECK(columnOf(layout, 5).label == "2");
    CHECK(columnOf(layout, 5).inlayDots == 1);
    CHECK(columnOf(layout, 12).label == "9");
    CHECK(columnOf(layout, 12).inlayDots == 2);
    CHECK(layout.columns.front().inlayDots == 0);
}

TEST_CASE("capo bar keeps the full neck with real numbers on the other frets", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kCapo, .highestFret = kStandardNeck, .capoLook = CapoLook::Bar});
    REQUIRE(layout.columns.size() == 23);
    CHECK(layout.columns.front().label.empty());
    for (std::int32_t fret = 1; fret <= kStandardNeck; ++fret)
    {
        if (fret != kCapo)
        {
            CHECK(columnOf(layout, fret).label == std::to_string(fret));
        }
    }
    for (std::int32_t fret = 0; fret < kCapo; ++fret)
    {
        CHECK_FALSE(columnOf(layout, fret).playable);
    }
    CHECK(columnOf(layout, kCapo).playable);
    CHECK(columnOf(layout, kCapo).isCapoFret);
    CHECK_FALSE(layout.columns.front().isCapoFret);
}

TEST_CASE("the capo's fret shows the capo in place of its number", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kCapo, .highestFret = kStandardNeck, .capoLook = CapoLook::Bar});
    CHECK(columnOf(layout, kCapo).label == "Capo 3");
}

TEST_CASE("with no capo both capo looks give the same columns", "[fretboard-layout]")
{
    const auto nut = layoutOf({.capoLook = CapoLook::Nut});
    const auto bar = layoutOf({.capoLook = CapoLook::Bar});
    REQUIRE(nut.columns.size() == bar.columns.size());
    for (std::size_t index = 0; index < nut.columns.size(); ++index)
    {
        CHECK(nut.columns[index].fret == bar.columns[index].fret);
        CHECK(nut.columns[index].label == bar.columns[index].label);
        CHECK(nut.columns[index].playable == bar.columns[index].playable);
    }
    CHECK(nut.columns.front().label.empty());
    CHECK(std::ranges::none_of(nut.columns, &FretColumn::isCapoFret));
    CHECK(std::ranges::none_of(bar.columns, &FretColumn::isCapoFret));
}

TEST_CASE("a capo one below the highest fret leaves one fret", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kStandardNeck - 1, .highestFret = kStandardNeck, .capoLook = CapoLook::Nut});
    REQUIRE(layout.columns.size() == 2);
    CHECK_THAT(layout.columns.back().width, WithinRel(kAvailable - kNut, kLayoutTolerance));
}

TEST_CASE("frets narrower than the minimum make the board scroll", "[fretboard-layout]")
{
    constexpr float kNarrow = 500.0f;
    const auto layout = layoutOf({.highestFret = kFullNeck, .spacing = FretSpacing::Realistic}, kNarrow);
    CHECK_THAT(columnOf(layout, kFullNeck).width, WithinRel(kMinFret, kLayoutTolerance));
    CHECK(layout.width > kNarrow);
}

TEST_CASE("left-handed mirrors frets and the capo bar", "[fretboard-layout]")
{
    constexpr NeckSetup kRightHanded{.capo = kCapo, .capoLook = CapoLook::Bar};
    auto leftHandedNeck = kRightHanded;
    leftHandedNeck.leftHanded = true;
    const auto right = layoutOf(kRightHanded);
    const auto left = layoutOf(leftHandedNeck);
    CHECK(left.columns.back().isNut);
    CHECK(columnOf(left, 1).left > columnOf(left, 2).left);
    const auto& leftCapo = columnOf(left, kCapo);
    const auto& rightCapo = columnOf(right, kCapo);
    CHECK(leftCapo.isCapoFret);
    CHECK_THAT(leftCapo.left, WithinRel(right.width - rightCapo.left - rightCapo.width, kLayoutTolerance));
}

TEST_CASE("clicks find the fret under the mouse", "[fretboard-layout]")
{
    const auto layout = layoutOf({});
    CHECK(fretAt(layout, centreOf(columnOf(layout, 5))) == 5);
    CHECK(fretAt(layout, centreOf(columnOf(layout, 0))) == 0);
}

TEST_CASE("clicks behind a capo bar find no fret", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kCapo, .capoLook = CapoLook::Bar});
    CHECK(fretAt(layout, centreOf(columnOf(layout, 1))) == std::nullopt);
    CHECK(fretAt(layout, centreOf(columnOf(layout, kCapo))) == kCapo);
    CHECK(fretAt(layout, -1.0f) == std::nullopt);
}

namespace
{

const guitarcomposer::guitar::Shape kDShape{
    {guitarcomposer::guitar::kMutedString, guitarcomposer::guitar::kMutedString, 0, 2, 3, 2}};
constexpr float kViewLeft = 100.0f;
constexpr float kViewWidth = 500.0f;
constexpr float kNarrowView = 200.0f;
constexpr XRange kWideRange{.left = 50.0f, .right = 400.0f};

} // namespace

TEST_CASE("a shape's area covers its lowest and highest columns", "[fretboard-layout]")
{
    const auto layout = layoutOf({});
    const auto range = shapeRange(layout, kDShape, 0);
    REQUIRE(range.has_value());
    CHECK_THAT(range->left, WithinRel(columnOf(layout, 0).left, kLayoutTolerance));
    CHECK_THAT(range->right, WithinRel(columnOf(layout, 3).left + columnOf(layout, 3).width, kLayoutTolerance));
}

TEST_CASE("a shape's area in a left-handed layout", "[fretboard-layout]")
{
    const auto layout = layoutOf({.leftHanded = true});
    const auto range = shapeRange(layout, kDShape, 0);
    REQUIRE(range.has_value());
    CHECK(range->left < range->right);
    CHECK_THAT(range->left, WithinRel(columnOf(layout, 3).left, kLayoutTolerance));
    CHECK_THAT(range->right, WithinRel(columnOf(layout, 0).left + columnOf(layout, 0).width, kLayoutTolerance));
}

TEST_CASE("a shape's area behind a capo bar leaves out muted strings", "[fretboard-layout]")
{
    const auto layout = layoutOf({.capo = kCapo, .capoLook = CapoLook::Bar});
    const auto range = shapeRange(layout, kDShape, kCapo);
    REQUIRE(range.has_value());
    CHECK_THAT(range->left, WithinRel(columnOf(layout, kCapo).left, kLayoutTolerance));
}

TEST_CASE("a shape with no sounding string has no area", "[fretboard-layout]")
{
    const auto silent = guitarcomposer::guitar::Shape::muted(guitarcomposer::guitar::standardTuning().stringCount());
    CHECK_FALSE(shapeRange(layoutOf({}), silent, 0).has_value());
}

TEST_CASE("scrolling keeps a visible range where it is", "[fretboard-layout]")
{
    CHECK_THAT(scrolledIntoView(kViewLeft, kViewWidth, {.left = 200.0f, .right = 300.0f}),
               WithinRel(kViewLeft, kLayoutTolerance));
}

TEST_CASE("scrolling moves the least to show a range", "[fretboard-layout]")
{
    constexpr XRange kLeftOfView{.left = 50.0f, .right = 150.0f};
    constexpr XRange kRightOfView{.left = 550.0f, .right = 700.0f};
    CHECK_THAT(scrolledIntoView(kViewLeft, kViewWidth, kLeftOfView), WithinRel(kLeftOfView.left, kLayoutTolerance));
    CHECK_THAT(scrolledIntoView(kViewLeft, kViewWidth, kRightOfView),
               WithinRel(kRightOfView.right - kViewWidth, kLayoutTolerance));
}

TEST_CASE("a range wider than the view shows its left edge", "[fretboard-layout]")
{
    CHECK_THAT(scrolledIntoView(kViewLeft, kNarrowView, kWideRange), WithinRel(kWideRange.left, kLayoutTolerance));
}

TEST_CASE("a wide range can keep its right edge in view", "[fretboard-layout]")
{
    CHECK_THAT(scrolledIntoView(kViewLeft, kNarrowView, kWideRange, PreferredEdge::Right),
               WithinRel(kWideRange.right - kNarrowView, kLayoutTolerance));
}

TEST_CASE("a fret wire lies on the side away from the nut", "[fretboard-layout]")
{
    constexpr XRange kColumn{.left = 100.0f, .right = 160.0f};
    constexpr float kWire = 2.0f;
    const auto rightHanded = wireRange(kColumn, kWire, false);
    const auto leftHanded = wireRange(kColumn, kWire, true);
    CHECK_THAT(rightHanded.left, WithinRel(158.0f, kLayoutTolerance));
    CHECK_THAT(rightHanded.right, WithinRel(160.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.left, WithinRel(100.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.right, WithinRel(102.0f, kLayoutTolerance));
}

TEST_CASE("a note fill touches its wire and keeps a gap from the last", "[fretboard-layout]")
{
    constexpr XRange kColumn{.left = 100.0f, .right = 160.0f};
    constexpr float kNutWire = 5.0f;
    constexpr float kGap = 2.0f;
    const auto rightHanded = fillRange(kColumn, kNutWire, kGap, false);
    const auto leftHanded = fillRange(kColumn, kNutWire, kGap, true);
    CHECK_THAT(rightHanded.left, WithinRel(102.0f, kLayoutTolerance));
    CHECK_THAT(rightHanded.right, WithinRel(155.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.left, WithinRel(105.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.right, WithinRel(158.0f, kLayoutTolerance));
}

TEST_CASE("the capo bar lies inside its fret clear of the wire", "[fretboard-layout]")
{
    constexpr XRange kColumn{.left = 100.0f, .right = 160.0f};
    constexpr float kWire = 2.0f;
    constexpr float kBar = 8.0f;
    constexpr float kGap = 2.0f;
    const auto rightHanded = capoBarRange(kColumn, kWire, kBar, kGap, false);
    const auto leftHanded = capoBarRange(kColumn, kWire, kBar, kGap, true);
    CHECK_THAT(rightHanded.left, WithinRel(148.0f, kLayoutTolerance));
    CHECK_THAT(rightHanded.right, WithinRel(156.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.left, WithinRel(104.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.right, WithinRel(112.0f, kLayoutTolerance));
}

TEST_CASE("a note fill in the capo's fret keeps a gap from the bar", "[fretboard-layout]")
{
    constexpr XRange kColumn{.left = 100.0f, .right = 160.0f};
    constexpr XRange kRightHandedBar{.left = 148.0f, .right = 156.0f};
    constexpr XRange kLeftHandedBar{.left = 104.0f, .right = 112.0f};
    constexpr float kGap = 2.0f;
    const auto rightHanded = fillRangeBesideCapo(kColumn, kRightHandedBar, kGap, false);
    const auto leftHanded = fillRangeBesideCapo(kColumn, kLeftHandedBar, kGap, true);
    CHECK_THAT(rightHanded.left, WithinRel(102.0f, kLayoutTolerance));
    CHECK_THAT(rightHanded.right, WithinRel(146.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.left, WithinRel(114.0f, kLayoutTolerance));
    CHECK_THAT(leftHanded.right, WithinRel(158.0f, kLayoutTolerance));
}
