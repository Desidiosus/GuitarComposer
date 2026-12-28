// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiRecorder.h"

#include "TestHelpers.h"
#include "engine/analysis/ChordGrouping.h"
#include "plugin/audio/Tempo.h"
#include "plugin/midi/MidiClip.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstdint>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using guitarcomposer::analysis::NoteEvent;
using guitarcomposer::theory::TimeSignature;

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr double kBpm = 120.0;
constexpr std::int32_t kChannel = 1;
constexpr std::int32_t kOtherChannel = 2;
constexpr TimeSignature kThreeFour{.numerator = 3};
constexpr juce::uint8 kSoftVelocity = 40;
constexpr juce::uint8 kHardVelocity = 110;

juce::MidiMessage press(const std::int32_t note, const juce::uint8 velocity = kHardVelocity,
                        const std::int32_t channel = kChannel)
{
    return juce::MidiMessage::noteOn(channel, note, velocity);
}

juce::MidiMessage release(const std::int32_t note, const std::int32_t channel = kChannel)
{
    return juce::MidiMessage::noteOff(channel, note);
}

class RecorderHarness
{
  public:
    RecorderHarness() { recorder.prepare(kSampleRate); }

    void playBeat(const std::vector<TimedMidiEvent>& played = {}, const double bpm = kBpm)
    {
        const double samplesPerBeat = kSecondsPerMinute * kSampleRate / bpm;
        juce::MidiBuffer buffer;
        for (const auto& [beat, message] : played)
        {
            buffer.addEvent(message, juce::roundToInt(beat * samplesPerBeat));
        }
        recorder.process(buffer, juce::roundToInt(samplesPerBeat), {.bpm = bpm, .signature = signature});
    }

    MidiRecorder recorder;
    TimeSignature signature{};
};

NoteEvent note(const double start, const double duration, const std::int32_t midiNote,
               const std::int32_t velocity = kHardVelocity)
{
    return {.startBeats = start, .durationBeats = duration, .note = midiNote, .velocity = velocity};
}

std::vector<std::string> chordNamesOf(const std::vector<NoteEvent>& notes)
{
    std::vector<std::string> names;
    for (const auto& chord : detectChords(notes, {}, testdata::shippedCatalogue(), {}).chords)
    {
        names.push_back(chord.name.text);
    }
    return names;
}

} // namespace

TEST_CASE("a recorded note keeps its start length and velocity", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60, kSoftVelocity)}});
    harness.playBeat({{.beat = 0.25, .message = release(60)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(0.5, 0.75, 60, kSoftVelocity)});
}

TEST_CASE("a note held through a tempo change counts beats at both tempos", "[midi-recorder]")
{
    constexpr double kSlowBpm = 60.0;
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60)}}, kSlowBpm);
    harness.playBeat({{.beat = 0.25, .message = release(60)}}, kBpm);

    CHECK(harness.recorder.stop().notes == std::vector{note(0.5, 0.75, 60)});
}

TEST_CASE("pressing a held note again ends the first and keeps both", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)},
                      {.beat = 0.25, .message = press(60, kSoftVelocity)},
                      {.beat = 0.75, .message = release(60)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 0.25, 60), note(0.25, 0.5, 60, kSoftVelocity)});
}

TEST_CASE("a take is in the order pressed and not the order released", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(40)},
                      {.beat = 0.25, .message = press(64)},
                      {.beat = 0.5, .message = release(64)},
                      {.beat = 0.75, .message = release(40)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 0.75, 40), note(0.25, 0.25, 64)});
}

TEST_CASE("a note released the moment it was pressed is not recorded", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60)}, {.beat = 0.5, .message = release(60)}});

    CHECK(harness.recorder.stop().notes.empty());
}

TEST_CASE("notes played before start or after stop are not recorded", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.playBeat({{.beat = 0.0, .message = press(48)}, {.beat = 0.5, .message = release(48)}});
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}, {.beat = 0.5, .message = release(60)}});
    const auto take = harness.recorder.stop().notes;
    harness.playBeat({{.beat = 0.0, .message = press(72)}, {.beat = 0.5, .message = release(72)}});

    CHECK(take == std::vector{note(1.0, 0.5, 60)});
}

TEST_CASE("a note still held when recording stops ends there", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(64)}});
    harness.playBeat();

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 2.0, 64)});
}

TEST_CASE("a second take has only its own notes", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}, {.beat = 0.5, .message = release(60)}});
    harness.playBeat({{.beat = 0.0, .message = press(64)}});
    harness.recorder.stop();
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(67)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(2.0, 1.0, 67)});
}

TEST_CASE("starting again while recording keeps the notes already played", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}, {.beat = 0.5, .message = release(60)}});
    harness.recorder.start();

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 0.5, 60)});
}

TEST_CASE("held notes are in the take while recording", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}, {.beat = 0.5, .message = release(60)}});
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(harness.recorder.collectPlayedNotes());
    CHECK(harness.recorder.currentTake().notes == std::vector{note(0.0, 0.5, 60), note(1.0, 1.0, 64)});
    CHECK_FALSE(harness.recorder.collectPlayedNotes());
}

TEST_CASE("clearing the current take keeps only the notes pressed afterwards", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(48)}, {.beat = 0.0, .message = press(52)}});
    harness.recorder.collectPlayedNotes();
    harness.playBeat({{.beat = 0.0, .message = release(48)}, {.beat = 0.5, .message = press(55)}});
    harness.recorder.clearCurrentTake();
    harness.playBeat({{.beat = 0.0, .message = release(52)},
                      {.beat = 0.0, .message = press(60)},
                      {.beat = 0.25, .message = release(55)},
                      {.beat = 0.5, .message = release(60)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(2.0, 0.5, 60)});
}

TEST_CASE("the same note on two channels keeps both lengths", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(64)},
                      {.beat = 0.25, .message = press(64, kSoftVelocity, kOtherChannel)},
                      {.beat = 0.5, .message = release(64)}});
    harness.playBeat({{.beat = 0.0, .message = release(64, kOtherChannel)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 0.5, 64), note(0.25, 0.75, 64, kSoftVelocity)});
}

TEST_CASE("all notes off leaves the notes of other channels held", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)},
                      {.beat = 0.0, .message = press(64, kHardVelocity, kOtherChannel)},
                      {.beat = 0.5, .message = juce::MidiMessage::allNotesOff(kChannel)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 0.5, 60), note(0.0, 1.0, 64)});
}

TEST_CASE("all notes off and all sound off end every held note of their channel", "[midi-recorder]")
{
    const auto off = GENERATE(juce::MidiMessage::allNotesOff(kChannel), juce::MidiMessage::allSoundOff(kChannel));
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat(
        {{.beat = 0.0, .message = press(60)}, {.beat = 0.0, .message = press(64)}, {.beat = 0.5, .message = off}});
    harness.playBeat();

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 0.5, 60), note(0.0, 0.5, 64)});
}

TEST_CASE("ending held notes ends them on every channel and goes on recording", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat(
        {{.beat = 0.0, .message = press(60)}, {.beat = 0.0, .message = press(64, kHardVelocity, kOtherChannel)}});
    harness.recorder.endHeldNotes();
    harness.playBeat({{.beat = 0.0, .message = press(67)}});

    CHECK(harness.recorder.stop().notes == std::vector{note(0.0, 1.0, 60), note(0.0, 1.0, 64), note(1.0, 1.0, 67)});
}

TEST_CASE("recorded chords and single notes come out in the order played", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(48)},
                      {.beat = 0.0, .message = press(52)},
                      {.beat = 0.0, .message = press(55)},
                      {.beat = 0.75, .message = release(48)},
                      {.beat = 0.75, .message = release(52)},
                      {.beat = 0.75, .message = release(55)}});
    harness.playBeat({{.beat = 0.0, .message = press(64)}, {.beat = 0.5, .message = release(64)}});

    CHECK(chordNamesOf(harness.recorder.stop().notes) == std::vector<std::string>{"C", "E"});
}

TEST_CASE("a take starts a bar at its first note", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.signature = kThreeFour;
    harness.recorder.start();
    harness.playBeat();
    harness.playBeat({{.beat = 0.5, .message = press(60)}});

    CHECK(harness.recorder.stop().meter.changes ==
          std::vector{TimeSignature{.startBeats = 1.5, .numerator = kThreeFour.numerator}});
}

TEST_CASE("a new time signature starts a bar at the next note", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.signature = kThreeFour;
    harness.playBeat();
    harness.playBeat({{.beat = 0.5, .message = press(64)}});

    CHECK(harness.recorder.stop().meter.changes ==
          std::vector{TimeSignature{}, TimeSignature{.startBeats = 2.5, .numerator = kThreeFour.numerator}});
}

TEST_CASE("clearing the current take starts a new bar at the next note", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.recorder.clearCurrentTake();
    harness.playBeat({{.beat = 0.5, .message = press(64)}});

    CHECK(harness.recorder.stop().meter.changes == std::vector{TimeSignature{.startBeats = 1.5}});
}
