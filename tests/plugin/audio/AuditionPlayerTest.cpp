// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/AuditionPlayer.h"

#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <limits>
#include <vector>

using namespace guitarcomposer::plugin;
namespace theory = guitarcomposer::theory;

namespace
{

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

} // namespace

TEST_CASE("audition snapshots release notes before the next chord starts", "[audition]")
{
    const auto [events] =
        makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60, 64}, {60, 67}}, .beatsPerChord = 2.0});

    REQUIRE(events.size() == 8);
    CHECK_THAT(events[2].beat, Catch::Matchers::WithinAbs(2.0, 1e-9));
    CHECK(events[2].message.isNoteOff());
    CHECK(events[3].message.isNoteOff());
    CHECK(events[4].message.isNoteOn());
}

TEST_CASE("audition of a clip with spans starts at its first chord", "[audition]")
{
    const auto [events] = makeAuditionSnapshot(
        MidiClip{.name = "test",
                 .chords = {{60}, {62}},
                 .spans = {{.startBeats = 4.0, .lengthBeats = 1.0}, {.startBeats = 6.0, .lengthBeats = 0.5}}});

    std::vector<double> beats;
    // ReSharper disable once CppUseStructuredBinding
    for (const auto& event : events)
    {
        beats.push_back(event.beat);
    }
    CHECK(beats == std::vector{0.0, 1.0, 2.0, 2.5});
}

TEST_CASE("chords without length are left out of auditions", "[audition]")
{
    const auto [events] = makeAuditionSnapshot(
        MidiClip{.name = "test",
                 .chords = {{60}, {62}},
                 .spans = {{.startBeats = 0.0, .lengthBeats = 0.0}, {.startBeats = 1.0, .lengthBeats = 1.0}}});

    REQUIRE(events.size() == 2);
    CHECK(events[0].message.isNoteOn());
    CHECK(events[0].message.getNoteNumber() == 62);
    CHECK_THAT(events[1].beat, Catch::Matchers::WithinAbs(1.0, 1e-9));
}

TEST_CASE("audition notes outside the MIDI range play once at the nearest valid note", "[audition]")
{
    constexpr std::int32_t kLowest = std::numeric_limits<std::int32_t>::min();
    constexpr std::int32_t kHighest = std::numeric_limits<std::int32_t>::max();
    const auto [events] =
        makeAuditionSnapshot(MidiClip{.name = "test",
                                      .chords = {{kLowest, theory::kLowestMidiNote - 1, theory::kLowestMidiNote, 64},
                                                 {theory::kHighestMidiNote, theory::kHighestMidiNote + 1, kHighest}},
                                      .beatsPerChord = 1.0});

    std::vector<std::vector<std::int32_t>> noteOns(3);
    std::vector<std::vector<std::int32_t>> noteOffs(3);
    for (const auto& [beat, message] : events)
    {
        (message.isNoteOn() ? noteOns : noteOffs)[static_cast<std::size_t>(beat)].push_back(message.getNoteNumber());
    }
    CHECK(noteOns ==
          std::vector<std::vector<std::int32_t>>{{theory::kLowestMidiNote, 64}, {theory::kHighestMidiNote}, {}});
    CHECK(noteOffs ==
          std::vector<std::vector<std::int32_t>>{{}, {theory::kLowestMidiNote, 64}, {theory::kHighestMidiNote}});
}

TEST_CASE("the player emits events at sample offsets inside each block", "[audition]")
{
    constexpr double kSampleRate = 48000.0;
    constexpr std::int32_t kBlockSize = 512;
    constexpr double kBpm = 120.0;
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
    CHECK_FALSE(player.isPlaying());
}

TEST_CASE("stopping releases sounding notes immediately", "[audition]")
{
    AuditionPlayer player;
    player.prepare(48000.0);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "test", .chords = {{60, 64}}, .beatsPerChord = 4.0}));

    juce::MidiBuffer block;
    player.process(block, 256, 120.0);
    player.requestStop();
    block.clear();
    player.process(block, 256, 120.0);

    const auto events = eventsIn(block);
    REQUIRE(events.size() == 2);
    CHECK_FALSE(events[0].noteOn);
    CHECK_FALSE(events[1].noteOn);
    CHECK_FALSE(player.isPlaying());
}

TEST_CASE("a new audition releases the previous one before starting", "[audition]")
{
    AuditionPlayer player;
    player.prepare(48000.0);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "first", .chords = {{60}}, .beatsPerChord = 4.0}));

    juce::MidiBuffer block;
    player.process(block, 256, 120.0);
    player.publish(makeAuditionSnapshot(MidiClip{.name = "second", .chords = {{67}}, .beatsPerChord = 4.0}));
    block.clear();
    player.process(block, 256, 120.0);

    const auto events = eventsIn(block);
    REQUIRE(events.size() == 2);
    CHECK(events[0].note == 60);
    CHECK_FALSE(events[0].noteOn);
    CHECK(events[1].note == 67);
    CHECK(events[1].noteOn);

    player.collectGarbage();
}
