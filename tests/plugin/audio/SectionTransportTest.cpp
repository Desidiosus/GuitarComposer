// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionTransport.h"

#include "plugin/midi/MidiClip.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinULP;

namespace
{

constexpr double kTolerance = 1e-9;
constexpr double kBpm = 120.0;
constexpr double kOneBeatSeconds = 0.5;
constexpr double kHalfBeatSeconds = 0.25;
constexpr double kLength = 16.0;
constexpr double kOneBeat = 1.0;

HostTransport playingAt(const double ppq)
{
    return {.playing = true, .ppq = ppq, .bpm = kBpm};
}

HostTransport stoppedDaw()
{
    return {.bpm = kBpm};
}

TransportStep advance(SectionTransport& transport, const HostTransport& host, const TransportCommands commands = {})
{
    return transport.advance(host, commands, kOneBeatSeconds, kLength, false);
}

constexpr double kCdSampleRate = 44100.0;
constexpr std::int64_t kOddBlockSamples = 441;
constexpr double kSlowBpm = 90.0;
constexpr std::int32_t kManyBlocks = 1000;

HostTransport playingAtSample(const std::int64_t sample)
{
    const double seconds = static_cast<double>(sample) / kCdSampleRate;
    return {.playing = true, .ppq = seconds * kSlowBpm / kSecondsPerMinute, .bpm = kSlowBpm};
}

std::vector<BeatWindow> oddBlockWindows(const std::int32_t blockCount, const double lengthBeats, const bool loop)
{
    SectionTransport transport;
    std::vector<BeatWindow> windows;
    for (std::int64_t block = 0; block < blockCount; ++block)
    {
        const auto step = transport.advance(playingAtSample(block * kOddBlockSamples), {},
                                            static_cast<double>(kOddBlockSamples) / kCdSampleRate, lengthBeats, loop);
        if (step.window)
        {
            windows.push_back(*step.window);
        }
    }
    return windows;
}

void checkWindow(const TransportStep& step, const double from, const double to)
{
    REQUIRE(step.window);
    CHECK_THAT(step.window->fromBeats, WithinAbs(from, kTolerance));
    CHECK_THAT(step.window->toBeats, WithinAbs(to, kTolerance));
}

void checkWindowFrom(const TransportStep& step, const double from)
{
    checkWindow(step, from, from + kOneBeat);
}

} // namespace

TEST_CASE("the DAW starting mid-bar anchors at the bar line", "[section-transport]")
{
    SectionTransport transport;
    auto host = playingAt(6.0);
    host.barStartPpq = 4.0;

    const auto step = advance(transport, host);

    CHECK(step.chase);
    checkWindowFrom(step, 2.0);
}

TEST_CASE("the DAW's reported bar start wins over counting bars", "[section-transport]")
{
    SectionTransport transport;
    auto host = playingAt(7.0);
    host.barStartPpq = 6.0;

    checkWindowFrom(advance(transport, host), 1.0);
}

TEST_CASE("without a reported bar start the meter finds the bar line", "[section-transport]")
{
    SectionTransport transport;
    auto host = playingAt(7.0);
    host.signature = {.numerator = 3, .denominator = 4};

    checkWindowFrom(advance(transport, host), 1.0);
}

TEST_CASE("a start just before a bar line anchors on it", "[section-transport]")
{
    SectionTransport reported;
    SectionTransport counted;
    auto host = playingAt(3.995);

    checkWindowFrom(advance(counted, host), 0.0);
    host.barStartPpq = 4.0;
    checkWindowFrom(advance(reported, host), 0.0);
}

TEST_CASE("starting at the loop start anchors there", "[section-transport]")
{
    SectionTransport transport;
    auto host = playingAt(18.0);
    host.loopStartPpq = 18.0;
    host.barStartPpq = 16.0;

    checkWindowFrom(advance(transport, host), 0.0);
}

TEST_CASE("a jump anchors at the new position", "[section-transport]")
{
    SectionTransport transport;
    transport.advance(playingAt(0.0), {}, kHalfBeatSeconds, kLength, false);
    transport.advance(playingAt(0.5), {}, kHalfBeatSeconds, kLength, false);

    const auto step = transport.advance(playingAt(10.0), {}, kHalfBeatSeconds, kLength, false);

    CHECK(step.releaseAll);
    CHECK(step.chase);
    checkWindow(step, 0.0, 0.5);
}

TEST_CASE("wobble below the tolerance keeps playing on", "[section-transport]")
{
    SectionTransport transport;
    transport.advance(playingAt(0.0), {}, kHalfBeatSeconds, kLength, false);
    transport.advance(playingAt(0.5), {}, kHalfBeatSeconds, kLength, false);

    const auto step =
        transport.advance(playingAt(1.0 + (kJumpToleranceBeats / 2)), {}, kHalfBeatSeconds, kLength, false);

    CHECK_FALSE(step.releaseAll);
    CHECK_FALSE(step.chase);
}

TEST_CASE("a tempo change keeps alignment", "[section-transport]")
{
    constexpr double kAdvanceBetweenTempos = 0.8;
    constexpr double kSlowBlockBeats = 0.75;
    SectionTransport transport;
    advance(transport, playingAt(0.0));

    const auto step = advance(transport, {.playing = true, .ppq = kAdvanceBetweenTempos, .bpm = kSlowBpm});

    CHECK_FALSE(step.releaseAll);
    checkWindow(step, 1.0, kAdvanceBetweenTempos + kSlowBlockBeats);
}

TEST_CASE("consecutive DAW windows share their boundary exactly", "[section-transport]")
{
    const auto windows = oddBlockWindows(kManyBlocks, kLength, false);

    REQUIRE(windows.size() == static_cast<std::size_t>(kManyBlocks));
    for (std::size_t index = 1; index < windows.size(); ++index)
    {
        CHECK_THAT(windows[index].fromBeats, WithinULP(windows[index - 1].toBeats, 0));
    }
}

TEST_CASE("the last window of a once pass reaches the section end", "[section-transport]")
{
    constexpr double kSectionBeats = 99.0;
    constexpr std::int32_t kBlocksPastTheEnd = 6700;

    const auto windows = oddBlockWindows(kBlocksPastTheEnd, kSectionBeats, false);

    REQUIRE_FALSE(windows.empty());
    CHECK(windows.back().fromBeats < kSectionBeats);
    CHECK(windows.back().toBeats >= kSectionBeats);
}

TEST_CASE("windows across a loop wrap meet exactly", "[section-transport]")
{
    constexpr double kSectionBeats = 1.0;
    std::int32_t wraps = 0;

    const auto windows = oddBlockWindows(kManyBlocks, kSectionBeats, true);

    for (std::size_t index = 1; index < windows.size(); ++index)
    {
        const double previousEnd = windows[index - 1].toBeats;
        if (previousEnd >= kSectionBeats)
        {
            ++wraps;
            CHECK_THAT(windows[index].fromBeats, WithinULP(previousEnd - kSectionBeats, 0));
        }
        else
        {
            CHECK_THAT(windows[index].fromBeats, WithinULP(previousEnd, 0));
        }
    }
    CHECK(wraps > 1);
}

TEST_CASE("the first block of a playing DAW counts as a start", "[section-transport]")
{
    SectionTransport transport;

    const auto step = advance(transport, playingAt(9.0));

    CHECK(step.chase);
    checkWindowFrom(step, 1.0);
}

TEST_CASE("looping wraps the position and once mode falls silent", "[section-transport]")
{
    constexpr double kSectionBeats = 8.0;
    constexpr double kNineBeatsSeconds = 4.5;
    SectionTransport looping;
    SectionTransport once;
    looping.advance(playingAt(0.0), {}, kNineBeatsSeconds, kSectionBeats, true);
    once.advance(playingAt(0.0), {}, kNineBeatsSeconds, kSectionBeats, false);

    checkWindowFrom(looping.advance(playingAt(9.0), {}, kOneBeatSeconds, kSectionBeats, true), 1.0);
    CHECK_FALSE(once.advance(playingAt(9.0), {}, kOneBeatSeconds, kSectionBeats, false).window);
    CHECK_FALSE(once.sounding(kSectionBeats, false));
}

TEST_CASE("an empty section never plays and never spins", "[section-transport]")
{
    SectionTransport transport;

    CHECK_FALSE(transport.advance(playingAt(0.0), {}, kOneBeatSeconds, 0.0, true).window);
    CHECK_FALSE(transport.advance(playingAt(1.0), {}, kOneBeatSeconds, 0.0, true).window);
    CHECK_FALSE(transport.sounding(0.0, true));
}

TEST_CASE("play with the DAW stopped runs the plugin clock", "[section-transport]")
{
    SectionTransport transport;

    const auto first = advance(transport, stoppedDaw(), {.play = true});
    CHECK(first.chase);
    checkWindow(first, 0.0, 1.0);
    checkWindow(advance(transport, stoppedDaw()), 1.0, 2.0);
}

TEST_CASE("the plugin clock stops at the end in once mode", "[section-transport]")
{
    constexpr double kSectionBeats = 2.0;
    SectionTransport transport;
    transport.advance(stoppedDaw(), {.play = true}, kOneBeatSeconds, kSectionBeats, false);
    transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false);

    const auto step = transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false);

    CHECK_FALSE(step.window);
    CHECK_FALSE(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, true).window);
}

TEST_CASE("the plugin clock stops on an empty section", "[section-transport]")
{
    const bool loop = GENERATE(true, false);
    SectionTransport transport;

    const auto step = transport.advance(stoppedDaw(), {.play = true}, kOneBeatSeconds, 0.0, loop);

    CHECK_FALSE(step.window);
    CHECK_FALSE(transport.sounding(0.0, loop));
}

TEST_CASE("the DAW starting takes over from the plugin clock", "[section-transport]")
{
    SectionTransport transport;
    advance(transport, stoppedDaw(), {.play = true});

    const auto step = advance(transport, playingAt(4.0));

    CHECK(step.releaseAll);
    CHECK(step.chase);
    checkWindowFrom(step, 0.0);
}

TEST_CASE("stop while the DAW plays stays silent through jumps", "[section-transport]")
{
    SectionTransport transport;
    advance(transport, playingAt(0.0));

    const auto stopped = advance(transport, playingAt(1.0), {.stop = true});
    CHECK(stopped.releaseAll);
    CHECK_FALSE(stopped.window);

    CHECK_FALSE(advance(transport, playingAt(2.0)).window);
    CHECK_FALSE(transport.sounding(kLength, false));

    const auto jumped = advance(transport, playingAt(10.0));
    CHECK_FALSE(jumped.window);
    CHECK_FALSE(jumped.releaseAll);
}

TEST_CASE("play after a silent jump rejoins from the jump", "[section-transport]")
{
    SectionTransport transport;
    advance(transport, playingAt(0.0));
    advance(transport, playingAt(1.0), {.stop = true});
    advance(transport, playingAt(10.0));

    const auto rejoined = advance(transport, playingAt(11.0), {.play = true});

    CHECK(rejoined.chase);
    checkWindowFrom(rejoined, kOneBeat);
}

TEST_CASE("play rejoins the DAW and keeps the anchor", "[section-transport]")
{
    SectionTransport transport;
    advance(transport, playingAt(0.0));
    advance(transport, playingAt(1.0), {.stop = true});
    advance(transport, playingAt(2.0));
    advance(transport, playingAt(3.0));
    advance(transport, playingAt(4.0));

    const auto step = advance(transport, playingAt(5.0), {.play = true});

    CHECK(step.chase);
    checkWindowFrom(step, 5.0);
}

TEST_CASE("play after an ended pass starts over at the DAW position", "[section-transport]")
{
    constexpr double kSectionBeats = 4.0;
    constexpr double kTenBeatsSeconds = 5.0;
    SectionTransport transport;
    transport.advance(playingAt(0.0), {}, kTenBeatsSeconds, kSectionBeats, false);

    const auto step = transport.advance(playingAt(10.0), {.play = true}, kOneBeatSeconds, kSectionBeats, false);

    checkWindowFrom(step, 0.0);
}

TEST_CASE("turning the loop on after an ended pass chases the chord", "[section-transport]")
{
    constexpr double kSectionBeats = 4.0;
    constexpr double kTenBeatsSeconds = 5.0;
    SectionTransport transport;
    transport.advance(playingAt(0.0), {}, kTenBeatsSeconds, kSectionBeats, false);
    transport.advance(playingAt(10.0), {}, kOneBeatSeconds, kSectionBeats, false);

    const auto step = transport.advance(playingAt(11.0), {}, kOneBeatSeconds, kSectionBeats, true);

    CHECK(step.chase);
    checkWindowFrom(step, 3.0);
}

TEST_CASE("the DAW stopping stops playback", "[section-transport]")
{
    SectionTransport transport;
    advance(transport, playingAt(0.0));

    const auto step = advance(transport, stoppedDaw());

    CHECK(step.releaseAll);
    CHECK_FALSE(step.window);
}

TEST_CASE("the DAW stopping after a finished pass stops playback", "[section-transport]")
{
    constexpr double kSectionBeats = 2.0;
    SectionTransport transport;
    transport.advance(playingAt(0.0), {}, kOneBeatSeconds, kSectionBeats, false);
    transport.advance(playingAt(1.0), {}, kOneBeatSeconds, kSectionBeats, false);
    REQUIRE_FALSE(transport.advance(playingAt(2.0), {}, kOneBeatSeconds, kSectionBeats, false).window);

    transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false);

    CHECK_FALSE(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, true).window);
}

TEST_CASE("play as the DAW stops starts the plugin clock", "[section-transport]")
{
    SectionTransport transport;
    advance(transport, playingAt(0.0));

    const auto step = advance(transport, stoppedDaw(), {.play = true});

    checkWindow(step, 0.0, kOneBeat);
    checkWindow(advance(transport, stoppedDaw()), kOneBeat, 2.0);
}

TEST_CASE("turning the loop off after a wrap plays the pass to its end", "[section-transport]")
{
    constexpr double kSectionBeats = 4.0;
    constexpr double kWrapWindowEnd = 4.5;
    SectionTransport transport;
    transport.advance(stoppedDaw(), {.play = true}, kOneBeatSeconds, kSectionBeats, true);
    transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, true);
    transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, true);
    checkWindow(transport.advance(stoppedDaw(), {}, kHalfBeatSeconds, kSectionBeats, true), 3.0, 3.5);
    checkWindow(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, true), 3.5, kWrapWindowEnd);

    checkWindow(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false), 0.5, 1.5);
    checkWindow(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false), 1.5, 2.5);
    checkWindow(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false), 2.5, 3.5);
    checkWindow(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false), 3.5, kWrapWindowEnd);
    CHECK_FALSE(transport.advance(stoppedDaw(), {}, kOneBeatSeconds, kSectionBeats, false).window);
}
