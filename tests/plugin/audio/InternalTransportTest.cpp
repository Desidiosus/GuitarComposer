// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/InternalTransport.h"

#include "plugin/audio/SectionTransport.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <optional>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr double kTolerance = 1e-9;
constexpr double kDawBpm = 120.0;
constexpr double kInternalBpm = 90.0;
constexpr double kSlowInternalBpm = 60.0;
constexpr double kOneSecond = 1.0;
constexpr double kHalfBeatSeconds = 0.25;
constexpr double kLength = 16.0;
constexpr double kDawPpq = 8.0;
constexpr std::int32_t kBlocks = 8;
constexpr analysis::TimeSignature kSevenEight{.startBeats = 0.0, .numerator = 7, .denominator = 8};

HostTransport playingDawAt(const double ppq)
{
    return {.playing = true, .ppq = ppq, .barStartPpq = ppq, .loopStartPpq = 0.0, .bpm = kDawBpm};
}

TransportStep advance(SectionTransport& transport, const HostTransport& host, const TransportCommands commands = {})
{
    return transport.advance(host, commands, kHalfBeatSeconds, kLength, false);
}

TransportStep advanceOneSecond(SectionTransport& transport, const HostTransport& host, const TransportCommands commands)
{
    return transport.advance(host, commands, kOneSecond, kLength, false);
}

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

TEST_CASE("with Follow host on the section plays at the DAW's tempo", "[internal-transport]")
{
    SectionTransport transport;

    const auto step = advanceOneSecond(transport, followedTransport(playingDawAt(kDawPpq), true, kSlowInternalBpm), {});

    REQUIRE(step.window);
    CHECK_THAT(step.window->fromBeats, WithinAbs(0.0, kTolerance));
    CHECK_THAT(step.window->toBeats, WithinAbs(kDawBpm / kSecondsPerMinute, kTolerance));
}

TEST_CASE("with Follow host off a playing DAW never starts the section", "[internal-transport]")
{
    SectionTransport transport;
    for (std::int32_t block = 0; block < kBlocks; ++block)
    {
        const double ppq = static_cast<double>(block) * kHalfBeatSeconds * kDawBpm / kSecondsPerMinute;
        CHECK_FALSE(advance(transport, followedTransport(playingDawAt(ppq), false, kDefaultInternalBpm)).window);
    }
}

TEST_CASE("turning Follow host off while the DAW plays stops the section", "[internal-transport]")
{
    SectionTransport transport;
    REQUIRE(advance(transport, followedTransport(playingDawAt(0.0), true, kInternalBpm)).window);

    const auto step = advance(transport, followedTransport(playingDawAt(0.5), false, kInternalBpm));

    CHECK(step.releaseAll);
    CHECK_FALSE(step.window);
    CHECK_FALSE(transport.sounding(kLength, false));
}

TEST_CASE("play with Follow host off runs at the internal tempo", "[internal-transport]")
{
    SectionTransport transport;

    const auto step =
        advanceOneSecond(transport, followedTransport(playingDawAt(kDawPpq), false, kSlowInternalBpm), {.play = true});

    REQUIRE(step.window);
    CHECK_THAT(step.window->fromBeats, WithinAbs(0.0, kTolerance));
    CHECK_THAT(step.window->toBeats, WithinAbs(kSlowInternalBpm / kSecondsPerMinute, kTolerance));
}
