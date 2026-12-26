// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/InternalTransport.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <optional>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr double kTolerance = 1e-9;
constexpr theory::TimeSignature kSevenEight{.startBeats = 0.0, .numerator = 7, .denominator = 8};

void checkTempo(const std::optional<double> parsed, const double expected)
{
    REQUIRE(parsed);
    CHECK_THAT(*parsed, WithinAbs(expected, kTolerance));
}

} // namespace

TEST_CASE("a typed tempo reads with or without the BPM unit", "[internal-transport]")
{
    checkTempo(parseTempo("120"), 120.0);
    checkTempo(parseTempo("92.5"), 92.5);
    checkTempo(parseTempo(" 100 bpm "), 100.0);
    checkTempo(parseTempo("140BPM"), 140.0);
}

TEST_CASE("a typed tempo keeps two decimals like the field shows", "[internal-transport]")
{
    checkTempo(parseTempo("92.556"), 92.56);
    checkTempo(parseTempo("120.004"), kDefaultInternalBpm);
}

TEST_CASE("a typed tempo takes a comma as the decimal point", "[internal-transport]")
{
    checkTempo(parseTempo("92,5"), 92.5);
    checkTempo(parseTempo("92,5 BPM"), 92.5);
    CHECK_FALSE(parseTempo("1,2,0"));
    CHECK_FALSE(parseTempo("92,5.0"));
}

TEST_CASE("a tempo outside 20 to 300 BPM is rejected", "[internal-transport]")
{
    CHECK_FALSE(parseTempo("19.9"));
    CHECK_FALSE(parseTempo("300.1"));
    CHECK_FALSE(parseTempo("0"));
    CHECK_FALSE(parseTempo("-120"));
    checkTempo(parseTempo("20"), kMinInternalBpm);
    checkTempo(parseTempo("300"), kMaxInternalBpm);
}

TEST_CASE("a tempo with junk in it is rejected", "[internal-transport]")
{
    CHECK_FALSE(parseTempo(""));
    CHECK_FALSE(parseTempo("fast"));
    CHECK_FALSE(parseTempo("120 bpmx"));
    CHECK_FALSE(parseTempo("12 0"));
    CHECK_FALSE(parseTempo("nan"));
    CHECK_FALSE(parseTempo("inf"));
}

TEST_CASE("tempo text rounds to two decimals and drops trailing zeros", "[internal-transport]")
{
    CHECK(tempoText(120.0) == "120");
    CHECK(tempoText(92.5) == "92.5");
    CHECK(tempoText(119.99997) == "120");
    CHECK(tempoText(87.126) == "87.13");
}

TEST_CASE("a typed time signature reads with spaces around the slash", "[internal-transport]")
{
    CHECK(parseTimeSignature("7/8") == kSevenEight);
    CHECK(parseTimeSignature(" 7 / 8 ") == kSevenEight);
}

TEST_CASE("a time signature the meter can't use is rejected", "[internal-transport]")
{
    for (const auto* typed : {"7/9", "0/4", "33/4", "4/64", "4", "4/", "/4", "4/4/4", "three/4", ""})
    {
        CAPTURE(typed);
        CHECK_FALSE(parseTimeSignature(typed));
    }
}

TEST_CASE("signature text is top over bottom", "[internal-transport]")
{
    CHECK(signatureText({.numerator = 6, .denominator = 8}) == "6/8");
}
