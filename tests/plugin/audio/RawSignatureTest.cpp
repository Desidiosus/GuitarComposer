// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/RawSignature.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

TEST_CASE("a valid host time signature is used as it is", "[hostmeter]")
{
    CHECK(signatureOf({.numerator = 6, .denominator = 8}) ==
          theory::TimeSignature{.startBeats = 0.0, .numerator = 6, .denominator = 8});
}

TEST_CASE("an unset or invalid host time signature reads as common time", "[hostmeter]")
{
    CHECK(signatureOf({}) == theory::TimeSignature{});
    CHECK(signatureOf({.numerator = 5, .denominator = 3}) == theory::TimeSignature{});
}
