// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/HostMeter.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

bool playsInCommonTime(const analysis::Meter& meter)
{
    return analysis::signatureAt(meter, 0.0) == analysis::TimeSignature{};
}

} // namespace

TEST_CASE("a host time signature becomes the song meter", "[hostmeter]")
{
    CHECK(meterOf({.numerator = 3, .denominator = 4}) ==
          analysis::Meter{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}});
    CHECK(meterOf({.numerator = 6, .denominator = 8}) ==
          analysis::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}});
}

TEST_CASE("a missing host time signature leaves the song in common time", "[hostmeter]")
{
    CHECK(playsInCommonTime(meterOf({})));
}

TEST_CASE("a host time signature that isn't a real meter is ignored", "[hostmeter]")
{
    CHECK(playsInCommonTime(meterOf({.numerator = 5, .denominator = 3})));
    CHECK(playsInCommonTime(meterOf({.numerator = 0, .denominator = 4})));
    CHECK(playsInCommonTime(meterOf({.numerator = 64, .denominator = 4})));
}

TEST_CASE("a valid host time signature is used as it is", "[hostmeter]")
{
    CHECK(signatureOf({.numerator = 6, .denominator = 8}) ==
          analysis::TimeSignature{.startBeats = 0.0, .numerator = 6, .denominator = 8});
}

TEST_CASE("an unset or invalid host time signature reads as common time", "[hostmeter]")
{
    CHECK(signatureOf({}) == analysis::TimeSignature{});
    CHECK(signatureOf({.numerator = 5, .denominator = 3}) == analysis::TimeSignature{});
}
