// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/ScaleRun.h"

#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

TEST_CASE("a scale run climbs one octave from the tonic", "[scale-run]")
{
    CHECK(scaleRun(key(theory::Letter::C, 0, "major")) ==
          std::vector<std::vector<std::int32_t>>{{60}, {62}, {64}, {65}, {67}, {69}, {71}, {72}});
    CHECK(scaleRun(key(theory::Letter::A, 0, "minor-pentatonic")) ==
          std::vector<std::vector<std::int32_t>>{{69}, {72}, {74}, {76}, {79}, {81}});
}
