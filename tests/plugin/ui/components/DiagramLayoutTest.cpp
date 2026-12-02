// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DiagramLayout.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

TEST_CASE("shapes near the nut are drawn from the first fret", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{guitar::kMutedString, 3, 2, 0, 1, 0}});
    CHECK(baseFret == 1);
    CHECK(rows == 5);
    CHECK(diagramLayout(guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 1, 3, 5, 5}}).baseFret == 1);
    CHECK(diagramLayout(guitar::Shape{{0, 0, 0, 0}}).baseFret == 1);
}

TEST_CASE("shapes up the neck start at their lowest fret", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{8, 10, 10, 9, 8, 8}});
    CHECK(baseFret == 8);
    CHECK(rows == 5);
    CHECK(diagramLayout(guitar::Shape{{guitar::kMutedString, 4, 6, 6, 6, guitar::kMutedString}}).baseFret == 4);
}

TEST_CASE("wide shapes get more rows", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{0, 7, 6, 4, 9, 0}});
    CHECK(baseFret == 4);
    CHECK(rows == 6);
}

TEST_CASE("a movable layout starts at the lowest fret", "[diagram]")
{
    const guitar::Shape shape{{guitar::kMutedString, 2, 4, 4, 4, 2}};
    CHECK(diagramLayout(shape, false).baseFret == 2);
    CHECK(diagramLayout(shape).baseFret == 1);
}

TEST_CASE("notes at the barre fret lie under the barre", "[diagram]")
{
    const guitar::Shape shape{{5, 7, 7, 6, 5, 5}};
    const guitar::Fingering fingering{.fingers = {1, 3, 4, 2, 1, 1}, .barres = {{.firstString = 0, .lastString = 5}}};
    CHECK(liesUnderBarre(shape, fingering, 0));
    CHECK(liesUnderBarre(shape, fingering, 4));
    CHECK_FALSE(liesUnderBarre(shape, fingering, 1));
    CHECK_FALSE(liesUnderBarre(shape, fingering, 3));
}

TEST_CASE("notes beside a partial barre are not under it", "[diagram]")
{
    const guitar::Shape shape{{5, 7, 7, 6, 5, 5}};
    const guitar::Fingering fingering{.fingers = {1, 3, 4, 2, 1, 1}, .barres = {{.firstString = 4, .lastString = 5}}};
    CHECK_FALSE(liesUnderBarre(shape, fingering, 0));
    CHECK(liesUnderBarre(shape, fingering, 4));
}

TEST_CASE("lines snap to device pixels from the window origin", "[diagram]")
{
    CHECK_THAT(snappedToPixel(10.3f, 0.4f, 1.25f), WithinAbs(10.0, 1e-4));
    CHECK_THAT(snappedToPixel(10.3f, 0.0f, 1.25f), WithinAbs(10.4, 1e-4));
    CHECK_THAT(snappedToPixel(10.3f, 0.0f, 1.0f), WithinAbs(10.0, 1e-4));
}

TEST_CASE("thin lines stay at least one device pixel wide", "[diagram]")
{
    CHECK_THAT(wholePixels(1.0f, 1.25f), WithinAbs(0.8, 1e-4));
    CHECK_THAT(wholePixels(1.0f, 1.5f), WithinAbs(4.0 / 3.0, 1e-4));
    CHECK_THAT(wholePixels(0.3f, 2.0f), WithinAbs(0.5, 1e-4));
    CHECK_THAT(wholePixels(4.0f, 1.25f), WithinAbs(4.0, 1e-4));
}
