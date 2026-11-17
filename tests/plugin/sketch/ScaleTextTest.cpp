// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleText.h"

#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <string>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

std::string modeOf(const std::string& scaleId)
{
    const auto* type = shippedCatalogue().scale(scaleId);
    REQUIRE(type != nullptr);
    return modeLabel(*type, shippedCatalogue());
}

} // namespace

TEST_CASE("modes read as the parent and an ordinal", "[scale-text]")
{
    CHECK(modeOf("major") == "Major 1st");
    CHECK(modeOf("dorian") == "Major 2nd");
    CHECK(modeOf("phrygian") == "Major 3rd");
    CHECK(modeOf("lydian") == "Major 4th");
    CHECK(modeOf("aeolian") == "Major 6th");
    CHECK(modeOf("harmonic-minor") == "Harmonic minor 1st");
}

TEST_CASE("a scale with no other modes has no mode label", "[scale-text]")
{
    CHECK(modeOf("persian") == "–");
    CHECK(modeOf("whole-tone") == "–");
}
