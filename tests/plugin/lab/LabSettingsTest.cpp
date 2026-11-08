// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabSettings.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

TEST_CASE("the Scale tab's degree follows the scale's size", "[state]")
{
    CHECK(scaleDegreeWithin(7, 6) == 6);
    CHECK(scaleDegreeWithin(5, 6) == 5);
    CHECK(scaleDegreeWithin(4, 6) == 4);
    CHECK(scaleDegreeWithin(7, 0) == 5);
}
