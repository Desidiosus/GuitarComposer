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
namespace theory = guitarcomposer::theory;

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
    double end = 0.0;
    for (const auto* holder : *file.getTrack(0))
    {
        const auto& message = holder->message;
        if (message.isNoteOnOrOff())
        {
            noteTicks.emplace_back(message.getNoteNumber(), juce::roundToInt(message.getTimeStamp()));
        }
        if (message.isEndOfTrackMetaEvent())
        {
            end = message.getTimeStamp();
        }
    }
    const std::int32_t beat = file.getTimeFormat();
    CHECK(noteTicks == std::vector<std::pair<std::int32_t, std::int32_t>>{
                           {60, beat}, {60, beat * 3 / 2}, {62, beat * 3}, {62, beat * 5}});
    CHECK(juce::roundToInt(end) == beat * 5);
}
