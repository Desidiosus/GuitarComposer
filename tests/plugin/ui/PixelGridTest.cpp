// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/PixelGrid.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

TEST_CASE("lines snap to device pixels from the window origin", "[pixels]")
{
    CHECK_THAT(snappedToPixel(10.3f, 0.4f, 1.25f), WithinAbs(10.0, 1e-4));
    CHECK_THAT(snappedToPixel(10.3f, 0.0f, 1.25f), WithinAbs(10.4, 1e-4));
    CHECK_THAT(snappedToPixel(10.3f, 0.0f, 1.0f), WithinAbs(10.0, 1e-4));
}

TEST_CASE("thin lines stay at least one device pixel wide", "[pixels]")
{
    CHECK_THAT(PixelGrid{.scale = 1.25f}.size(1.0f), WithinAbs(0.8, 1e-4));
    CHECK_THAT(PixelGrid{.scale = 1.5f}.size(1.0f), WithinAbs(4.0 / 3.0, 1e-4));
    CHECK_THAT(PixelGrid{.scale = 2.0f}.size(0.3f), WithinAbs(0.5, 1e-4));
    CHECK_THAT(PixelGrid{.scale = 1.25f}.size(4.0f), WithinAbs(4.0, 1e-4));
}
