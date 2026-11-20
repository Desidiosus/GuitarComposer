// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleColour.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

TEST_CASE("stepping loops past both ends", "[scale-colour]")
{
    CHECK(steppedColour(ScaleColour::Triads, -1) == ScaleColour::SecondInversion);
    CHECK(steppedColour(ScaleColour::SecondInversion, 1) == ScaleColour::Triads);
    CHECK(steppedColour(ScaleColour::Sevenths, 1) == ScaleColour::Ninths);
}
