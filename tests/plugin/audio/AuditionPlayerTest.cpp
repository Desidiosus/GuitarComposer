// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/AuditionPlayer.h"

#include "engine/theory/time/Beats.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <limits>
#include <ranges>
#include <vector>

using namespace guitarcomposer::plugin;
namespace theory = guitarcomposer::theory;

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr std::int32_t kBlockSize = 512;
constexpr double kBpm = 120.0;

struct Event
{
    std::int32_t sample;
    bool noteOn;
    std::int32_t note;
};

std::vector<Event> eventsIn(const juce::MidiBuffer& buffer)
{
    std::vector<Event> events;
    for (const auto metadata : buffer)
    {
        if (const auto message = metadata.getMessage(); message.isNoteOnOrOff())
        {
            events.push_back(
                {.sample = metadata.samplePosition, .noteOn = message.isNoteOn(), .note = message.getNoteNumber()});
        }
    }
    return events;
}

std::vector<Event> remainingEvents(AuditionPlayer& player)
{
    constexpr std::int32_t kLongestBlock = std::numeric_limits<std::int32_t>::max();
    constexpr double kAnyBpm = 120.0;
    juce::MidiBuffer block;
    player.process(block, kLongestBlock, kAnyBpm);
    return eventsIn(block);
}

} // namespace

TEST_CASE("audition snapshots release notes before the next chord starts", "[audition]")
{
    const auto [events] =
        makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60, 64}, {60, 67}}, .beatsPerChord = 2.0});

    REQUIRE(events.size() == 8);
    CHECK_THAT(events[2].beat, Catch::Matchers::WithinAbs(2.0, theory::kBeatTolerance));
    CHECK(events[2].message.isNoteOff());
    CHECK(events[3].message.isNoteOff());
    CHECK(events[4].message.isNoteOn());
}

TEST_CASE("audition of a clip with timings starts at its first chord", "[audition]")
{
    const auto [events] = makeAuditionSnapshot(
        MidiClip{.name = "test",
                 .chords = {{60}, {62}},
                 .timings = {{.startBeats = 4.0, .lengthBeats = 1.0}, {.startBeats = 6.0, .lengthBeats = 0.5}}});

    const auto beats = events | std::views::transform(&TimedMidiEvent::beat) | std::ranges::to<std::vector>();
    CHECK(beats == std::vector{0.0, 1.0, 2.0, 2.5});
}

TEST_CASE("chords without length are left out of auditions", "[audition]")
{
    const auto [events] = makeAuditionSnapshot(
        MidiClip{.name = "test",
                 .chords = {{60}, {62}},
                 .timings = {{.startBeats = 0.0, .lengthBeats = 0.0}, {.startBeats = 1.0, .lengthBeats = 1.0}}});

    REQUIRE(events.size() == 2);
    CHECK(events[0].message.isNoteOn());
    CHECK(events[0].message.getNoteNumber() == 62);
    CHECK_THAT(events[1].beat, Catch::Matchers::WithinAbs(1.0, theory::kBeatTolerance));
}

TEST_CASE("the player emits events at sample offsets inside each block", "[audition]")
{
    constexpr double kSecondsPerMinute = 60.0;
    constexpr std::int32_t kNoteOffSample = static_cast<std::int32_t>(kSampleRate * kSecondsPerMinute / kBpm);

    AuditionPlayer player;
    player.prepare(kSampleRate);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60}}, .beatsPerChord = 1.0}));

    juce::MidiBuffer block;
    player.process(block, kBlockSize, kBpm);
    REQUIRE(eventsIn(block).size() == 1);
    CHECK(eventsIn(block)[0].noteOn);
    CHECK(eventsIn(block)[0].sample == 0);

    for (std::int32_t blockIndex = 1; blockIndex < kNoteOffSample / kBlockSize; ++blockIndex)
    {
        block.clear();
        player.process(block, kBlockSize, kBpm);
        CHECK(eventsIn(block).empty());
    }
    block.clear();
    player.process(block, kBlockSize, kBpm);
    REQUIRE(eventsIn(block).size() == 1);
    CHECK_FALSE(eventsIn(block)[0].noteOn);
    CHECK(eventsIn(block)[0].sample == kNoteOffSample % kBlockSize);
    CHECK(remainingEvents(player).empty());
}

TEST_CASE("stopping releases sounding notes immediately", "[audition]")
{
    AuditionPlayer player;
    player.prepare(kSampleRate);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60, 64}}, .beatsPerChord = 4.0}));

    juce::MidiBuffer block;
    player.process(block, kBlockSize, kBpm);
    player.requestStop();
    block.clear();
    player.process(block, kBlockSize, kBpm);

    const auto events = eventsIn(block);
    REQUIRE(events.size() == 2);
    CHECK_FALSE(events[0].noteOn);
    CHECK_FALSE(events[1].noteOn);
    CHECK(remainingEvents(player).empty());
}

TEST_CASE("a new audition releases the previous one before starting", "[audition]")
{
    AuditionPlayer player;
    player.prepare(kSampleRate);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "first", .chords = {{60}}, .beatsPerChord = 4.0}));

    juce::MidiBuffer block;
    player.process(block, kBlockSize, kBpm);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "second", .chords = {{67}}, .beatsPerChord = 4.0}));
    block.clear();
    player.process(block, kBlockSize, kBpm);

    const auto events = eventsIn(block);
    REQUIRE(events.size() == 2);
    CHECK(events[0].note == 60);
    CHECK_FALSE(events[0].noteOn);
    CHECK(events[1].note == 67);
    CHECK(events[1].noteOn);

    player.collectGarbage();
}

TEST_CASE("an audition counts as playing before the audio side starts it", "[audition]")
{
    AuditionPlayer player;
    const auto id = player.publish(makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60}}}));

    CHECK(player.playing(id));
}

TEST_CASE("an audition plays until its last note ends", "[audition]")
{
    AuditionPlayer player;
    player.prepare(kSampleRate);
    const auto id =
        player.publish(makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60}, {62}}, .beatsPerChord = 1.0}));

    juce::MidiBuffer block;
    player.process(block, kBlockSize, kBpm);
    CHECK(player.playing(id));

    CHECK_FALSE(remainingEvents(player).empty());
    CHECK_FALSE(player.playing(id));
}

TEST_CASE("a stopped audition no longer plays", "[audition]")
{
    AuditionPlayer player;
    player.prepare(kSampleRate);
    const auto id = player.publish(makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60}}}));

    juce::MidiBuffer block;
    player.process(block, kBlockSize, kBpm);
    player.requestStop();
    player.process(block, kBlockSize, kBpm);

    CHECK_FALSE(player.playing(id));
}

TEST_CASE("a new audition ends the one it replaces", "[audition]")
{
    AuditionPlayer player;
    player.prepare(kSampleRate);
    const auto first = player.publish(makeAuditionSnapshot(MidiClip{.name = "first", .chords = {{60}}}));

    juce::MidiBuffer block;
    player.process(block, kBlockSize, kBpm);
    const auto second = player.publish(makeAuditionSnapshot(MidiClip{.name = "second", .chords = {{67}}}));
    player.process(block, kBlockSize, kBpm);

    CHECK_FALSE(player.playing(first));
    CHECK(player.playing(second));

    player.collectGarbage();
}
