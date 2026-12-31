// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/FontScale.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::plugin;

namespace
{

std::int32_t pixelsAt(const std::int32_t fontPercent, const float pixels)
{
    return scaledPixels(pixels, fontScaleAt(fontPercent));
}

} // namespace

TEST_CASE("Lengths keep their size at the normal font size")
{
    CHECK(pixelsAt(100, 1.0f) == 1);
    CHECK(pixelsAt(100, 36.0f) == 36);
}

TEST_CASE("Scaled lengths round to the nearest whole pixel")
{
    CHECK(pixelsAt(90, 36.0f) == 32);
    CHECK(pixelsAt(90, 24.0f) == 22);
    CHECK(pixelsAt(110, 36.0f) == 40);
    CHECK(pixelsAt(110, 24.0f) == 26);
}

TEST_CASE("Scaled lengths halfway between two pixels round to the even one")
{
    CHECK(pixelsAt(125, 22.0f) == 28);
    CHECK(pixelsAt(125, 26.0f) == 32);
    CHECK(pixelsAt(150, 3.0f) == 4);
    CHECK(pixelsAt(150, 11.0f) == 16);
}
