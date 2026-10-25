// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/MidiClip.h"

#include "engine/theory/Constants.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <utility>
#include <vector>

using namespace guitarcomposer::plugin;
namespace theory = guitarcomposer::theory;

TEST_CASE("clips become one-track MIDI files at the given tempo", "[midiclip]")
{
    const auto file = toMidiFile(
        MidiClip{.name = "test", .chords = {{60, 64, 67}, {62, 65, 69}}, .beatsPerChord = 2.0}, 100.0);

    REQUIRE(file.getNumTracks() == 1);
    const auto* track = file.getTrack(0);
    int noteOns = 0;
    int lastNoteOff = 0;
    int tempoMicroseconds = 0;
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
    constexpr int kLowest = std::numeric_limits<int>::min();
    constexpr int kHighest = std::numeric_limits<int>::max();
    const auto file =
        toMidiFile(MidiClip{.name = "test",
                            .chords = {{kLowest, theory::kLowestMidiNote - 1, theory::kLowestMidiNote, 64},
                                       {theory::kHighestMidiNote, theory::kHighestMidiNote + 1, kHighest}},
                            .beatsPerChord = 1.0},
                   120.0);

    std::vector<std::vector<int>> noteOns(3);
    std::vector<std::vector<int>> noteOffs(3);
    for (const auto* holder : *file.getTrack(0))
    {
        if (const auto& message = holder->message; message.isNoteOnOrOff())
        {
            const auto beat =
                static_cast<std::size_t>(juce::roundToInt(message.getTimeStamp()) / file.getTimeFormat());
            (message.isNoteOn() ? noteOns : noteOffs)[beat].push_back(message.getNoteNumber());
        }
    }
    CHECK(noteOns ==
          std::vector<std::vector<int>>{{theory::kLowestMidiNote, 64}, {theory::kHighestMidiNote}, {}});
    CHECK(noteOffs ==
          std::vector<std::vector<int>>{{}, {theory::kLowestMidiNote, 64}, {theory::kHighestMidiNote}});
}

TEST_CASE("clips with spans keep each chord's start and length", "[midiclip]")
{
    const auto file =
        toMidiFile(MidiClip{.name = "test",
                            .chords = {{60}, {62}},
                            .spans = {{.start = 1.0, .length = 0.5}, {.start = 3.0, .length = 2.0}}},
                   120.0);

    std::vector<std::pair<int, int>> noteTicks;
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
    const int beat = file.getTimeFormat();
    CHECK(noteTicks ==
          std::vector<std::pair<int, int>>{{60, beat}, {60, beat * 3 / 2}, {62, beat * 3}, {62, beat * 5}});
    CHECK(juce::roundToInt(end) == beat * 5);
}
