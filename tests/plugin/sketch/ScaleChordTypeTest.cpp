// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChordType.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

TEST_CASE("stepping loops past both ends", "[scale-chord-type]")
{
    CHECK(steppedChordType(ScaleChordType::Triads, -1) == ScaleChordType::SecondInversion);
    CHECK(steppedChordType(ScaleChordType::SecondInversion, 1) == ScaleChordType::Triads);
    CHECK(steppedChordType(ScaleChordType::Sevenths, 1) == ScaleChordType::Ninths);
}
