// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionPlayer.h"

#include "plugin/midi/MidiClip.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr std::int32_t kBlockSize = 441;
constexpr double kBpm = 120.0;
constexpr double kBlockBeats = kBlockSize / kSampleRate * kBpm / kSecondsPerMinute;
constexpr auto kOneSecond = static_cast<std::int64_t>(kSampleRate);
constexpr std::int64_t kTwoSeconds = 2 * kOneSecond;
constexpr double kTolerance = 1e-9;

struct Event
{
    std::int64_t sample = 0;
    bool on = false;
    std::int32_t note = 0;

    bool operator==(const Event&) const = default;
};

NoteSet noteSet(const std::initializer_list<std::int32_t> notes)
{
    return noteSetOf({notes.begin(), notes.size()});
}

const NoteSet kC = noteSet({60, 64, 67});
const NoteSet kC7 = noteSet({60, 64, 67, 70});
const NoteSet kG = noteSet({55, 59, 62});
const NoteSet kAm = noteSet({57, 60, 64});
const NoteSet kF = noteSet({53, 57, 60});

SectionTimeline twoChordSection()
{
    return {.chords = {{.startBeats = 0.0, .endBeats = 2.0, .notes = kC},
                       {.startBeats = 2.0, .endBeats = 4.0, .notes = kG}},
            .lengthBeats = 4.0};
}

SectionTimeline oneChordSection()
{
    return {.chords = {{.startBeats = 0.0, .endBeats = 4.0, .notes = kC}}, .lengthBeats = 4.0};
}

SectionTimeline fourChordSection()
{
    return {.chords = {{.startBeats = 0.0, .endBeats = 2.0, .notes = kC},
                       {.startBeats = 2.0, .endBeats = 4.0, .notes = kG},
                       {.startBeats = 4.0, .endBeats = 6.0, .notes = kAm},
                       {.startBeats = 6.0, .endBeats = 8.0, .notes = kF}},
            .lengthBeats = 8.0};
}

std::vector<Event> edges(const std::int64_t sample, const bool on, const NoteSet& notes)
{
    std::vector<Event> events;
    forEachNote(notes, [&](const std::int32_t note) { events.push_back({.sample = sample, .on = on, .note = note}); });
    return events;
}

std::vector<Event> ons(const std::int64_t sample, const NoteSet& notes)
{
    return edges(sample, true, notes);
}

std::vector<Event> offs(const std::int64_t sample, const NoteSet& notes)
{
    return edges(sample, false, notes);
}

std::vector<Event> concat(const std::initializer_list<std::vector<Event>> parts)
{
    return parts | std::views::join | std::ranges::to<std::vector>();
}

std::vector<Event> eventsAt(const std::vector<Event>& events, const std::int64_t sample)
{
    return events | std::views::filter([sample](const Event& event) { return event.sample == sample; }) |
           std::ranges::to<std::vector>();
}

NoteSet soundingAfter(const std::vector<Event>& events)
{
    NoteSet sounding;
    for (const auto& event : events)
    {
        sounding.set(static_cast<std::size_t>(event.note), event.on);
    }
    return sounding;
}

std::int32_t blocksFor(const double seconds)
{
    return static_cast<std::int32_t>(std::ceil(seconds * kSampleRate / kBlockSize));
}

std::int64_t samplesIn(const std::int32_t blocks)
{
    return std::int64_t{blocks} * kBlockSize;
}

struct SectionPlayerHarness
{
    SectionPlayerHarness() { player.prepare(kSampleRate); }

    std::vector<Event> run(const std::int32_t blocks)
    {
        std::vector<Event> events;
        for (std::int32_t block = 0; block < blocks; ++block)
        {
            juce::MidiBuffer buffer;
            player.process(buffer, kBlockSize, host(), loop);
            for (const auto metadata : buffer)
            {
                const auto message = metadata.getMessage();
                events.push_back({.sample = std::int64_t{block} * kBlockSize + metadata.samplePosition,
                                  .on = message.isNoteOn(),
                                  .note = message.getNoteNumber()});
            }
            if (hostPpq)
            {
                *hostPpq += kBlockBeats;
            }
        }
        return events;
    }

    [[nodiscard]] HostTransport host() const
    {
        if (!hostPpq)
        {
            return {.bpm = kBpm};
        }
        return {.playing = true, .ppq = hostPpq, .barStartPpq = 0.0, .bpm = kBpm};
    }

    SectionPlayer player;
    bool loop = false;
    std::optional<double> hostPpq{};
};

} // namespace

template <> struct Catch::StringMaker<Event>
{
    static std::string convert(const Event& event)
    {
        return std::format("{} {} {}", event.sample, event.on ? "on" : "off", event.note);
    }
};

TEST_CASE("play plays the section once and releases every note", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();

    const auto events = harness.run(blocksFor(2.5));

    CHECK(events == concat({ons(0, kC), offs(kOneSecond, kC), ons(kOneSecond, kG), offs(kTwoSeconds, kG)}));
    CHECK_FALSE(harness.player.playing());
}

TEST_CASE("looping restarts the first chord after the last one ends", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();

    const auto events = harness.run(blocksFor(2.5));

    CHECK(eventsAt(events, kTwoSeconds) == concat({offs(kTwoSeconds, kG), ons(kTwoSeconds, kC)}));
    CHECK(soundingAfter(events) == kC);
    CHECK(harness.player.playing());
}

TEST_CASE("starting mid-chord chases the chord", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.hostPpq = 1.0;

    CHECK(harness.run(1) == ons(0, kC));
    CHECK(harness.player.playing());
}

TEST_CASE("a jump releases sounding notes and chases the new spot", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(twoChordSection());
    harness.hostPpq = 0.0;
    harness.run(blocksFor(1.5));

    harness.hostPpq = 7.0;

    CHECK(harness.run(1) == concat({offs(0, kG), ons(0, kC)}));
}

TEST_CASE("a jump into the chord that is sounding keeps it ringing", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(twoChordSection());
    harness.hostPpq = 0.0;
    harness.run(blocksFor(0.5));

    harness.hostPpq = 7.0;

    CHECK(harness.run(1).empty());
    CHECK(harness.player.playing());
}

TEST_CASE("the host taking over keeps the chord that is sounding", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();
    harness.run(blocksFor(0.5));

    harness.hostPpq = 0.0;
    const auto events = harness.run(blocksFor(1.5));

    CHECK(events == concat({offs(kOneSecond, kC), ons(kOneSecond, kG)}));
}

TEST_CASE("an edit keeps notes that still sound", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();
    harness.run(blocksFor(0.5));

    auto edited = twoChordSection();
    edited.chords.front().notes = kC7;
    harness.player.publish(edited);

    CHECK(harness.run(1) == ons(0, noteSet({70})));
}

TEST_CASE("an edit releases notes that no longer sound", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();
    harness.run(blocksFor(0.5));

    auto edited = twoChordSection();
    edited.chords.erase(edited.chords.begin());
    harness.player.publish(edited);

    CHECK(harness.run(1) == offs(0, kC));
}

TEST_CASE("a shortened looping section wraps into its new length", "[section-player]")
{
    const std::int32_t playedBlocks = blocksFor(3.0);
    const std::int64_t nextLoopSample = 2 * kTwoSeconds - samplesIn(playedBlocks);

    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(fourChordSection());
    harness.player.requestPlay();
    auto events = harness.run(playedBlocks);

    harness.player.publish(twoChordSection());
    const auto afterEdit = harness.run(blocksFor(1.5));

    CHECK(afterEdit == concat({offs(0, kF), ons(0, kG), offs(nextLoopSample, kG), ons(nextLoopSample, kC)}));
    events.insert(events.end(), afterEdit.begin(), afterEdit.end());
    CHECK(soundingAfter(events) == kC);
}

TEST_CASE("stop releases every sounding note", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();
    harness.run(blocksFor(0.5));

    harness.player.requestStop();

    CHECK(harness.run(1) == offs(0, kC));
    CHECK_FALSE(harness.player.playing());
}

TEST_CASE("turning the loop on after an ended pass sounds the chord", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(oneChordSection());
    harness.hostPpq = 0.0;
    harness.run(blocksFor(2.5));

    harness.loop = true;

    CHECK(harness.run(1) == ons(0, kC));
    CHECK(harness.player.playing());
}

TEST_CASE("lengthening an ended pass strikes the new chord once", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(oneChordSection());
    harness.hostPpq = 0.0;
    harness.run(blocksFor(2.5));

    auto lengthened = oneChordSection();
    lengthened.chords.push_back({.startBeats = 4.0, .endBeats = 8.0, .notes = kG});
    lengthened.lengthBeats = 8.0;
    harness.player.publish(lengthened);

    CHECK(harness.run(1) == ons(0, kG));
}

TEST_CASE("the host stopping releases every sounding note", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.hostPpq = 0.0;
    harness.run(blocksFor(0.5));

    harness.hostPpq.reset();

    CHECK(harness.run(1) == offs(0, kC));
    CHECK_FALSE(harness.player.playing());
}

TEST_CASE("a loop shorter than the block repeats inside the block", "[section-player]")
{
    constexpr double kTinyBlockFraction = 0.3;
    const SectionTimeline tiny{
        .chords = {{.startBeats = 0.0, .endBeats = kBlockBeats * kTinyBlockFraction, .notes = kC}},
        .lengthBeats = kBlockBeats * kTinyBlockFraction};

    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(tiny);
    harness.player.requestPlay();

    const auto events = harness.run(1);

    const auto passStart = [](const std::int32_t pass) { return std::lround(pass * kTinyBlockFraction * kBlockSize); };
    CHECK(events == concat({ons(0, kC), offs(passStart(1), kC), ons(passStart(1), kC), offs(passStart(2), kC),
                            ons(passStart(2), kC), offs(passStart(3), kC), ons(passStart(3), kC)}));
}

TEST_CASE("turning the loop off right after a wrap finishes the pass", "[section-player]")
{
    const std::int32_t loopedBlocks = blocksFor(2.0);
    const std::int64_t chordChangeSample = kTwoSeconds + kOneSecond - samplesIn(loopedBlocks);
    const std::int64_t passEndSample = chordChangeSample + kOneSecond;

    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();
    auto events = harness.run(loopedBlocks);

    harness.loop = false;
    const auto afterLoopOff = harness.run(blocksFor(2.5));

    CHECK(afterLoopOff == concat({offs(chordChangeSample, kC), ons(chordChangeSample, kG), offs(passEndSample, kG)}));
    events.insert(events.end(), afterLoopOff.begin(), afterLoopOff.end());
    CHECK(soundingAfter(events).none());
    CHECK_FALSE(harness.player.playing());
}

TEST_CASE("a chase just before the end still starts the next pass", "[section-player]")
{
    constexpr double kBlockFractionBeforeEnd = 0.25;
    constexpr double kLastChordBeats = kBlockBeats * kBlockFractionBeforeEnd;
    constexpr double kSectionBeats = 4.0;
    const SectionTimeline endsOnSameChord{
        .chords = {{.startBeats = 0.0, .endBeats = kSectionBeats - kLastChordBeats, .notes = kC},
                   {.startBeats = kSectionBeats - kLastChordBeats, .endBeats = kSectionBeats, .notes = kC}},
        .lengthBeats = kSectionBeats};
    const std::int64_t wrapSample = std::lround(kBlockSize * kBlockFractionBeforeEnd);

    SectionPlayerHarness harness;
    harness.loop = true;
    harness.player.publish(endsOnSameChord);
    harness.player.requestPlay();
    harness.run(blocksFor(0.5));

    harness.hostPpq = kSectionBeats - kLastChordBeats;

    CHECK(harness.run(1) == concat({offs(wrapSample, kC), ons(wrapSample, kC)}));
}

TEST_CASE("the playing beat follows playback", "[section-player]")
{
    constexpr double kBeatsPerSecond = kBpm / kSecondsPerMinute;
    const std::int32_t blocks = blocksFor(1.0);
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    harness.player.requestPlay();

    harness.run(blocks);

    REQUIRE(harness.player.playingBeat());
    CHECK_THAT(*harness.player.playingBeat(),
               WithinAbs(static_cast<double>(samplesIn(blocks)) / kSampleRate * kBeatsPerSecond, kTolerance));
}

TEST_CASE("a stopped player has no playing beat", "[section-player]")
{
    SectionPlayerHarness harness;
    harness.player.publish(twoChordSection());
    CHECK_FALSE(harness.player.playingBeat());

    harness.player.requestPlay();
    harness.run(1);
    harness.player.requestStop();
    harness.run(1);

    CHECK_FALSE(harness.player.playingBeat());
}
