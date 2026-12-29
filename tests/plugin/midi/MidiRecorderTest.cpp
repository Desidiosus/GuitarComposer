// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiRecorder.h"

#include "TestHelpers.h"
#include "engine/analysis/ChordGrouping.h"
#include "plugin/audio/Tempo.h"
#include "plugin/midi/MidiClip.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using guitarcomposer::analysis::DetectionMode;
using guitarcomposer::analysis::NoteEvent;
using guitarcomposer::session::Recording;
using guitarcomposer::theory::BarPosition;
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
        host.bpm = bpm;
        juce::MidiBuffer buffer;
        for (const auto& [beat, message] : played)
        {
            buffer.addEvent(message, juce::roundToInt(beat * samplesPerBeat));
        }
        recorder.process(buffer, juce::roundToInt(samplesPerBeat), host);
        if (host.playing)
        {
            *host.ppq += 1.0;
        }
    }

    MidiRecorder recorder;
    HostTransport host;
};

NoteEvent note(const double start, const double duration, const std::int32_t midiNote,
               const std::int32_t velocity = kHardVelocity)
{
    return {.startBeats = start, .durationBeats = duration, .note = midiNote, .velocity = velocity};
}

std::vector<std::string> chordNamesOf(const std::vector<NoteEvent>& notes)
{
    std::vector<std::string> names;
    for (const auto& chord : detectChords(notes, {}, DetectionMode::Complex, testdata::shippedCatalogue(), {}).chords)
    {
        names.push_back(chord.name.text);
    }
    return names;
}

Recording recordingOf(const Recording& take)
{
    Recording recording;
    appendTake(recording, take);
    return recording;
}

std::vector<BarPosition> barPositionsOf(const Recording& take)
{
    const auto recording = recordingOf(take);
    std::vector<BarPosition> positions;
    for (const auto& recorded : recording.notes)
    {
        positions.push_back(barPosition(recording.meter, recorded.startBeats));
    }
    return positions;
}

} // namespace

TEST_CASE("a recorded note keeps its length and velocity", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60, kSoftVelocity)}});
    harness.playBeat({{.beat = 0.25, .message = release(60)}});

    CHECK(recordingOf(harness.recorder.stop()).notes == std::vector{note(0.0, 0.75, 60, kSoftVelocity)});
}

TEST_CASE("a note held through a tempo change counts beats at both tempos", "[midi-recorder]")
{
    constexpr double kSlowBpm = 60.0;
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60)}}, kSlowBpm);
    harness.playBeat({{.beat = 0.25, .message = release(60)}}, kBpm);

    CHECK(recordingOf(harness.recorder.stop()).notes == std::vector{note(0.0, 0.75, 60)});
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
    const auto take = harness.recorder.stop();
    harness.playBeat({{.beat = 0.0, .message = press(72)}, {.beat = 0.5, .message = release(72)}});

    CHECK(recordingOf(take).notes == std::vector{note(0.0, 0.5, 60)});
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

    CHECK(recordingOf(harness.recorder.stop()).notes == std::vector{note(0.0, 1.0, 67)});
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

    CHECK(recordingOf(harness.recorder.stop()).notes == std::vector{note(0.0, 0.5, 60)});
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
    harness.host.signature = kThreeFour;
    harness.recorder.start();
    harness.playBeat();
    harness.playBeat({{.beat = 0.5, .message = press(60)}});

    CHECK(recordingOf(harness.recorder.stop()) ==
          Recording{.notes = {note(0.0, 0.5, 60)}, .meter = {.changes = {kThreeFour}}});
}

TEST_CASE("a new time signature starts a bar at the next note", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.signature = kThreeFour;
    harness.playBeat();
    harness.playBeat({{.beat = 0.5, .message = press(64)}});

    CHECK(recordingOf(harness.recorder.stop()).meter.changes ==
          std::vector{TimeSignature{}, TimeSignature{.startBeats = 2.5, .numerator = kThreeFour.numerator}});
}

TEST_CASE("clearing the current take starts a new bar at the next note", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.recorder.clearCurrentTake();
    harness.playBeat({{.beat = 0.5, .message = press(64)}});

    CHECK(recordingOf(harness.recorder.stop()) ==
          Recording{.notes = {note(0.0, 0.5, 64)}, .meter = {.changes = {TimeSignature{}}}});
}

TEST_CASE("a take that starts mid-bar keeps its place in the host's bar", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 6.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 3.5}});
}

TEST_CASE("a take uses the bar line the host reports", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 6.0, .barStartPpq = 5.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 2.0}});
}

TEST_CASE("a take that starts on a bar line inside an audio block has no empty bar", "[midi-recorder]")
{
    const auto signature = GENERATE(TimeSignature{}, kThreeFour);
    const double roundingErrorBeats = GENERATE(0.0, 1e-12);
    RecorderHarness harness;
    harness.host = {
        .playing = true, .ppq = barLengthInBeats(signature) - 0.5 - roundingErrorBeats, .signature = signature};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 1.0}});
}

TEST_CASE("a take starts a bar when the host starts just before its bar line", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 3.995, .barStartPpq = 4.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 1.0}});
}

TEST_CASE("a take follows the host's bars when the host jumps back", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 2.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.ppq = 1.0;
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) ==
          std::vector{BarPosition{.bar = 1, .beatInBar = 3.0}, BarPosition{.bar = 2, .beatInBar = 2.0}});
}

TEST_CASE("a take follows the host's bars when the host jumps ahead", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 0.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.ppq = 10.0;
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) ==
          std::vector{BarPosition{.bar = 1, .beatInBar = 1.0}, BarPosition{.bar = 1, .beatInBar = 3.0}});
}

TEST_CASE("starting the host during a take moves the next note to the host's beat", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host = {.playing = true, .ppq = 8.0};
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) ==
          std::vector{BarPosition{.bar = 1, .beatInBar = 1.0}, BarPosition{.bar = 2, .beatInBar = 1.0}});
}

TEST_CASE("the first note after the host stops starts a new bar", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 1.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.playing = false;
    harness.playBeat();
    harness.playBeat({{.beat = 0.0, .message = press(64)}});
    harness.playBeat({{.beat = 0.0, .message = press(67)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 2.0},
                                                                 BarPosition{.bar = 2, .beatInBar = 1.0},
                                                                 BarPosition{.bar = 2, .beatInBar = 2.0}});
}

TEST_CASE("releasing a note after the host stops leaves the new bar to the next note", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 1.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.playing = false;
    harness.playBeat({{.beat = 0.0, .message = release(60)}});
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) ==
          std::vector{BarPosition{.bar = 1, .beatInBar = 2.0}, BarPosition{.bar = 2, .beatInBar = 1.0}});
}

TEST_CASE("the host stopping starts a new bar even if no notes came while it played", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host = {.playing = true, .ppq = 0.0};
    harness.playBeat();
    harness.host.playing = false;
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) ==
          std::vector{BarPosition{.bar = 1, .beatInBar = 1.0}, BarPosition{.bar = 2, .beatInBar = 1.0}});
}

TEST_CASE("a note stays in its bar when the host is slightly behind the tempo", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 0.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.ppq = 0.95;
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) ==
          std::vector{BarPosition{.bar = 1, .beatInBar = 1.0}, BarPosition{.bar = 1, .beatInBar = 1.95}});
}

TEST_CASE("a new time signature starts at the host's bar line", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 3.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.5, .message = press(60)}});
    harness.host.signature = kThreeFour;
    harness.host.barStartPpq = 4.0;
    harness.playBeat({{.beat = 0.5, .message = press(64)}});
    harness.playBeat();
    harness.playBeat();
    harness.playBeat({{.beat = 0.0, .message = press(67)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 4.5},
                                                                 BarPosition{.bar = 2, .beatInBar = 1.5},
                                                                 BarPosition{.bar = 3, .beatInBar = 1.0}});
}

TEST_CASE("a strum on the bar line of a new time signature stays in one bar", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 3.25};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(48)}, {.beat = 0.875, .message = press(60)}});
    harness.host.signature = kThreeFour;
    harness.host.barStartPpq = 4.0;
    harness.playBeat({{.beat = 0.0, .message = press(64)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 4.25},
                                                                 BarPosition{.bar = 2, .beatInBar = 1.125},
                                                                 BarPosition{.bar = 2, .beatInBar = 1.25}});
}

TEST_CASE("a jump to another time signature leaves the earlier notes in their bar", "[midi-recorder]")
{
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = 0.0};
    harness.recorder.start();
    harness.playBeat({{.beat = 0.0, .message = press(60)}});
    harness.host.ppq = 10.0;
    harness.playBeat({{.beat = 0.0, .message = press(64)}});
    harness.host = {.playing = true, .ppq = 22.0, .barStartPpq = 20.0, .signature = kThreeFour};
    harness.playBeat({{.beat = 0.0, .message = press(67)}});

    CHECK(barPositionsOf(harness.recorder.stop()) == std::vector{BarPosition{.bar = 1, .beatInBar = 1.0},
                                                                 BarPosition{.bar = 1, .beatInBar = 3.0},
                                                                 BarPosition{.bar = 2, .beatInBar = 3.0}});
}

TEST_CASE("an arpeggio that starts mid-bar gives the same chords as in a MIDI file", "[midi-recorder]")
{
    constexpr double kNoteBeats = 0.5;
    std::vector<NoteEvent> fileNotes;
    double start = 2.0;
    for (const auto midiNote : {48, 52, 55, 60, 53, 57, 60, 65, 53, 57, 60, 65, 55, 59, 62, 67, 55, 59, 62, 67})
    {
        fileNotes.push_back(note(start, kNoteBeats, midiNote));
        start += kNoteBeats;
    }
    RecorderHarness harness;
    harness.host = {.playing = true, .ppq = fileNotes.front().startBeats};
    harness.recorder.start();
    for (std::size_t index = 0; index + 1 < fileNotes.size(); index += 2)
    {
        harness.playBeat({{.beat = 0.0, .message = juce::MidiMessage::allNotesOff(kChannel)},
                          {.beat = 0.0, .message = press(fileNotes[index].note)},
                          {.beat = kNoteBeats, .message = juce::MidiMessage::allNotesOff(kChannel)},
                          {.beat = kNoteBeats, .message = press(fileNotes[index + 1].note)}});
    }
    const auto recording = recordingOf(harness.recorder.stop());

    CHECK(chordNamesOf(recording.notes) == std::vector<std::string>{"C", "F", "G"});
    CHECK(chordNamesOf(recording.notes) == chordNamesOf(fileNotes));
}
