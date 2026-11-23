// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiClip.h"

#include "engine/theory/Constants.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

using namespace guitarcomposer::plugin;
namespace analysis = guitarcomposer::analysis;
namespace theory = guitarcomposer::theory;

namespace
{

struct WrittenSignature
{
    std::int32_t tick = 0;
    std::int32_t numerator = 0;
    std::int32_t denominator = 0;

    bool operator==(const WrittenSignature&) const = default;
};

const MidiClip kOneBarChord{.name = "test", .chords = {{60}}, .beatsPerChord = 4.0};

MidiClip withMeter(const analysis::Meter& meter)
{
    auto clip = kOneBarChord;
    clip.meter = meter;
    return clip;
}

MidiClip withLength(const double lengthBeats)
{
    auto clip = kOneBarChord;
    clip.lengthBeats = lengthBeats;
    return clip;
}

std::vector<WrittenSignature> timeSignaturesIn(const juce::MidiFile& file)
{
    std::vector<WrittenSignature> signatures;
    for (const auto* holder : *file.getTrack(0))
    {
        if (const auto& message = holder->message; message.isTimeSignatureMetaEvent())
        {
            WrittenSignature signature{.tick = juce::roundToInt(message.getTimeStamp())};
            message.getTimeSignatureInfo(signature.numerator, signature.denominator);
            signatures.push_back(signature);
        }
    }
    return signatures;
}

std::int32_t trackEndTick(const juce::MidiFile& file)
{
    std::int32_t end = -1;
    for (const auto* holder : *file.getTrack(0))
    {
        if (holder->message.isEndOfTrackMetaEvent())
        {
            end = juce::roundToInt(holder->message.getTimeStamp());
        }
    }
    return end;
}

} // namespace

TEST_CASE("clips become one-track MIDI files at the given tempo", "[midiclip]")
{
    const auto file =
        toMidiFile(MidiClip{.name = "test", .chords = {{60, 64, 67}, {62, 65, 69}}, .beatsPerChord = 2.0}, 100.0);

    REQUIRE(file.getNumTracks() == 1);
    const auto* track = file.getTrack(0);
    std::int32_t noteOns = 0;
    std::int32_t lastNoteOff = 0;
    std::int32_t tempoMicroseconds = 0;
    for (const auto* holder : *track)
    {
        const auto& message = holder->message;
        if (message.isNoteOn())
        {
            ++noteOns;
        }
        if (message.isNoteOff())
        {
            lastNoteOff = std::max(lastNoteOff, juce::roundToInt(message.getTimeStamp()));
        }
        if (message.isTempoMetaEvent())
        {
            tempoMicroseconds = juce::roundToInt(message.getTempoSecondsPerQuarterNote() * 1'000'000.0);
        }
    }
    CHECK(noteOns == 6);
    CHECK(lastNoteOff == 4 * file.getTimeFormat());
    CHECK(tempoMicroseconds == 600000);
}

TEST_CASE("exported notes outside the MIDI range move once to the nearest valid note", "[midiclip]")
{
    constexpr std::int32_t kLowest = std::numeric_limits<std::int32_t>::min();
    constexpr std::int32_t kHighest = std::numeric_limits<std::int32_t>::max();
    const auto file =
        toMidiFile(MidiClip{.name = "test",
                            .chords = {{kLowest, theory::kLowestMidiNote - 1, theory::kLowestMidiNote, 64},
                                       {theory::kHighestMidiNote, theory::kHighestMidiNote + 1, kHighest}},
                            .beatsPerChord = 1.0},
                   120.0);

    std::vector<std::vector<std::int32_t>> noteOns(3);
    std::vector<std::vector<std::int32_t>> noteOffs(3);
    for (const auto* holder : *file.getTrack(0))
    {
        if (const auto& message = holder->message; message.isNoteOnOrOff())
        {
            const auto beat = static_cast<std::size_t>(juce::roundToInt(message.getTimeStamp()) / file.getTimeFormat());
            (message.isNoteOn() ? noteOns : noteOffs)[beat].push_back(message.getNoteNumber());
        }
    }
    CHECK(noteOns ==
          std::vector<std::vector<std::int32_t>>{{theory::kLowestMidiNote, 64}, {theory::kHighestMidiNote}, {}});
    CHECK(noteOffs ==
          std::vector<std::vector<std::int32_t>>{{}, {theory::kLowestMidiNote, 64}, {theory::kHighestMidiNote}});
}

TEST_CASE("clips with spans keep each chord's start and length", "[midiclip]")
{
    const auto file = toMidiFile(
        MidiClip{.name = "test",
                 .chords = {{60}, {62}},
                 .spans = {{.startBeats = 1.0, .lengthBeats = 0.5}, {.startBeats = 3.0, .lengthBeats = 2.0}}},
        120.0);

    std::vector<std::pair<std::int32_t, std::int32_t>> noteTicks;
    for (const auto* holder : *file.getTrack(0))
    {
        const auto& message = holder->message;
        if (message.isNoteOnOrOff())
        {
            noteTicks.emplace_back(message.getNoteNumber(), juce::roundToInt(message.getTimeStamp()));
        }
    }
    const std::int32_t beat = file.getTimeFormat();
    CHECK(noteTicks == std::vector<std::pair<std::int32_t, std::int32_t>>{
                           {60, beat}, {60, beat * 3 / 2}, {62, beat * 3}, {62, beat * 5}});
    CHECK(trackEndTick(file) == beat * 5);
}

TEST_CASE("clips write every meter change at its own tick", "[midiclip]")
{
    const auto file = toMidiFile(withMeter({.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4},
                                                        {.startBeats = 6.0, .numerator = 6, .denominator = 8}}}),
                                 120.0);

    const std::int32_t beat = file.getTimeFormat();
    CHECK(timeSignaturesIn(file) ==
          std::vector<WrittenSignature>{{.tick = 0, .numerator = 3, .denominator = 4},
                                        {.tick = 6 * beat, .numerator = 6, .denominator = 8}});
}

TEST_CASE("clips without a meter are written in common time", "[midiclip]")
{
    const auto file = toMidiFile(kOneBarChord, 120.0);

    CHECK(timeSignaturesIn(file) == std::vector<WrittenSignature>{{.tick = 0, .numerator = 4, .denominator = 4}});
}

TEST_CASE("a meter starting after the clip start begins in common time", "[midiclip]")
{
    const auto file =
        toMidiFile(withMeter({.changes = {{.startBeats = 4.0, .numerator = 3, .denominator = 4}}}), 120.0);

    const std::int32_t beat = file.getTimeFormat();
    CHECK(timeSignaturesIn(file) ==
          std::vector<WrittenSignature>{{.tick = 0, .numerator = 4, .denominator = 4},
                                        {.tick = 4 * beat, .numerator = 3, .denominator = 4}});
}

TEST_CASE("the clip length moves the track end past the last note", "[midiclip]")
{
    const auto file = toMidiFile(withLength(8.0), 120.0);

    CHECK(trackEndTick(file) == 8 * file.getTimeFormat());
}

TEST_CASE("a clip length shorter than its notes leaves the track end at the last note", "[midiclip]")
{
    const auto file = toMidiFile(withLength(2.0), 120.0);

    CHECK(trackEndTick(file) == 4 * file.getTimeFormat());
}
