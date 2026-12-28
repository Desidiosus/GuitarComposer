// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiFileImport.h"

#include "engine/theory/time/Beats.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

using namespace guitarcomposer::plugin;
namespace analysis = guitarcomposer::analysis;
namespace theory = guitarcomposer::theory;

namespace
{

constexpr std::int32_t kTicksPerBeat = 480;

juce::MidiMessage at(juce::MidiMessage message, const double beat)
{
    message.setTimeStamp(beat * kTicksPerBeat);
    return message;
}

juce::MidiMessageSequence track(const std::vector<juce::MidiMessage>& messages)
{
    juce::MidiMessageSequence sequence;
    for (const auto& message : messages)
    {
        sequence.addEvent(message);
    }
    return sequence;
}

juce::MidiMessageSequence notes(const std::int32_t channel, const std::vector<std::int32_t>& midiNotes,
                                const double start, const double end)
{
    juce::MidiMessageSequence sequence;
    for (const std::int32_t note : midiNotes)
    {
        sequence.addEvent(at(juce::MidiMessage::noteOn(channel, note, juce::uint8{90}), start));
        sequence.addEvent(at(juce::MidiMessage::noteOff(channel, note), end));
    }
    return sequence;
}

MidiFileResult read(const std::vector<juce::MidiMessageSequence>& tracks, const std::int32_t timeFormat = kTicksPerBeat)
{
    juce::MidiFile file;
    if (timeFormat > 0)
    {
        file.setTicksPerQuarterNote(timeFormat);
    }
    else
    {
        file.setSmpteTimeFormat(25, 40);
    }
    for (const auto& sequence : tracks)
    {
        file.addTrack(sequence);
    }

    juce::MemoryOutputStream out;
    REQUIRE(file.writeTo(out));
    juce::MemoryInputStream in(out.getData(), out.getDataSize(), false);
    return readMidiFile(in);
}

} // namespace

TEST_CASE("note-on and note-off pairs become note events in beats", "[midifile]")
{
    const auto contents = read({notes(1, {60, 64}, 1.0, 2.5)});

    REQUIRE(contents.has_value());
    REQUIRE(contents->tracks.size() == 1);
    CHECK(contents->tracks[0].events ==
          std::vector<analysis::NoteEvent>{{.startBeats = 1.0, .durationBeats = 1.5, .note = 60, .velocity = 90},
                                           {.startBeats = 1.0, .durationBeats = 1.5, .note = 64, .velocity = 90}});
}

TEST_CASE("a note-on with velocity 0 ends the note", "[midifile]")
{
    const auto contents = read({track({at(juce::MidiMessage::noteOn(1, 60, juce::uint8{80}), 0.0),
                                       at(juce::MidiMessage::noteOn(1, 60, juce::uint8{0}), 2.0)})});

    REQUIRE(contents.has_value());
    REQUIRE(contents->tracks[0].events.size() == 1);
    CHECK_THAT(contents->tracks[0].events[0].durationBeats, Catch::Matchers::WithinAbs(2.0, theory::kBeatTolerance));
}

TEST_CASE("notes still held at the end of a track end at its last event", "[midifile]")
{
    const auto contents = read({track({at(juce::MidiMessage::noteOn(1, 60, juce::uint8{80}), 0.0),
                                       at(juce::MidiMessage::controllerEvent(1, 7, 100), 3.0)})});

    REQUIRE(contents.has_value());
    CHECK_THAT(contents->tracks[0].events[0].durationBeats, Catch::Matchers::WithinAbs(3.0, theory::kBeatTolerance));
}

TEST_CASE("notes pair up per channel", "[midifile]")
{
    const auto contents =
        read({track({at(juce::MidiMessage::noteOn(1, 60, juce::uint8{80}), 0.0),
                     at(juce::MidiMessage::noteOn(2, 60, juce::uint8{80}), 1.0),
                     at(juce::MidiMessage::noteOff(2, 60), 2.0), at(juce::MidiMessage::noteOff(1, 60), 4.0)})});

    REQUIRE(contents.has_value());
    const auto& events = contents->tracks[0].events;
    REQUIRE(events.size() == 2);
    CHECK_THAT(events[0].durationBeats, Catch::Matchers::WithinAbs(4.0, theory::kBeatTolerance));
    CHECK_THAT(events[1].durationBeats, Catch::Matchers::WithinAbs(1.0, theory::kBeatTolerance));
}

TEST_CASE("drum notes on channel 10 are dropped", "[midifile]")
{
    auto mixed = notes(10, {36, 38}, 0.0, 1.0);
    mixed.addSequence(notes(1, {48}, 0.0, 1.0), 0.0);

    const auto contents = read({mixed});

    REQUIRE(contents.has_value());
    REQUIRE(contents->tracks[0].events.size() == 1);
    CHECK(contents->tracks[0].events[0].note == 48);
}

TEST_CASE("only tracks with notes are listed with their names", "[midifile]")
{
    auto named = notes(1, {60}, 0.0, 1.0);
    named.addEvent(juce::MidiMessage::textMetaEvent(3, "Piano"));

    const auto contents = read({track({juce::MidiMessage::tempoMetaEvent(500000)}), named, notes(2, {48}, 0.0, 1.0)});

    REQUIRE(contents.has_value());
    REQUIRE(contents->tracks.size() == 2);
    CHECK(contents->tracks[0].name == "Piano");
    CHECK(contents->tracks[1].name == "Track 3");
}

TEST_CASE("the busiest track is the default and the first one wins a tie", "[midifile]")
{
    const auto contents = read({notes(1, {60}, 0.0, 1.0), notes(1, {60, 64}, 0.0, 1.0), notes(1, {48, 52}, 0.0, 1.0)});

    REQUIRE(contents.has_value());
    CHECK(busiestTrack(*contents) == 1);
}

TEST_CASE("all tracks merge into one list in time order", "[midifile]")
{
    const auto contents = read({notes(1, {72}, 1.0, 2.0), notes(1, {48}, 0.0, 2.0)});

    REQUIRE(contents.has_value());
    const auto events = allTrackEvents(*contents);
    REQUIRE(events.size() == 2);
    CHECK(events[0].note == 48);
    CHECK(events[1].note == 72);
}

TEST_CASE("the track options offer all tracks and then each track by name", "[midifile]")
{
    auto named = notes(1, {60}, 0.0, 1.0);
    named.addEvent(juce::MidiMessage::textMetaEvent(3, "Piano"));

    const auto contents = read({named, notes(2, {48}, 0.0, 1.0)});

    REQUIRE(contents.has_value());
    const auto options = trackOptions(*contents);
    REQUIRE(options.size() == 3);
    CHECK(options[0].label == "All tracks");
    CHECK_FALSE(options[0].track.has_value());
    CHECK(options[1].label == "Piano");
    CHECK(options[1].track == 0);
    CHECK(options[2].label == "Track 2");
    CHECK(options[2].track == 1);
}

TEST_CASE("a chosen track gives only its own notes", "[midifile]")
{
    const auto contents = read({notes(1, {72}, 1.0, 2.0), notes(1, {48}, 0.0, 2.0)});

    REQUIRE(contents.has_value());
    const auto events = chosenEvents(*contents, 1);
    REQUIRE(events.size() == 1);
    CHECK(events[0].note == 48);
    CHECK(chosenEvents(*contents, std::nullopt) == allTrackEvents(*contents));
}

TEST_CASE("time signatures from every track make up the meter", "[midifile]")
{
    const auto contents =
        read({track({at(juce::MidiMessage::timeSignatureMetaEvent(3, 4), 0.0)}), notes(1, {60}, 0.0, 1.0),
              track({at(juce::MidiMessage::timeSignatureMetaEvent(6, 8), 6.0)})});

    REQUIRE(contents.has_value());
    CHECK(contents->meter == theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4},
                                                       {.startBeats = 6.0, .numerator = 6, .denominator = 8}}});
}

TEST_CASE("a repeated note-on ends the held note of the same pitch", "[midifile]")
{
    const auto contents = read(
        {track({at(juce::MidiMessage::noteOn(1, 60, juce::uint8{90}), 0.0),
                at(juce::MidiMessage::noteOn(1, 60, juce::uint8{90}), 1.0), at(juce::MidiMessage::noteOff(1, 60), 2.0),
                at(juce::MidiMessage::controllerEvent(1, 7, 100), 8.0)})});

    REQUIRE(contents.has_value());
    REQUIRE(contents->tracks[0].events.size() == 2);
    CHECK_THAT(contents->tracks[0].events[0].durationBeats, Catch::Matchers::WithinAbs(1.0, theory::kBeatTolerance));
    CHECK_THAT(contents->tracks[0].events[1].durationBeats, Catch::Matchers::WithinAbs(1.0, theory::kBeatTolerance));
}

TEST_CASE("notes without length are left out", "[midifile]")
{
    const auto contents = read(
        {track({at(juce::MidiMessage::noteOn(1, 60, juce::uint8{90}), 0.0), at(juce::MidiMessage::noteOff(1, 60), 0.0),
                at(juce::MidiMessage::noteOn(1, 64, juce::uint8{90}), 1.0), at(juce::MidiMessage::noteOff(1, 64), 2.0),
                at(juce::MidiMessage::noteOn(1, 72, juce::uint8{90}), 2.0), at(juce::MidiMessage::noteOff(1, 72), 2.0),
                at(juce::MidiMessage::noteOn(1, 60, juce::uint8{90}), 3.0), at(juce::MidiMessage::noteOff(1, 60), 4.0),
                at(juce::MidiMessage::noteOn(1, 67, juce::uint8{90}), 4.0)})});

    REQUIRE(contents.has_value());
    CHECK(contents->tracks[0].events ==
          std::vector<analysis::NoteEvent>{{.startBeats = 1.0, .durationBeats = 1.0, .note = 64, .velocity = 90},
                                           {.startBeats = 3.0, .durationBeats = 1.0, .note = 60, .velocity = 90}});
}

TEST_CASE("a note is kept when an extra note-off comes right before it", "[midifile]")
{
    const auto contents = read(
        {track({at(juce::MidiMessage::noteOff(1, 60), 1.0), at(juce::MidiMessage::noteOn(1, 60, juce::uint8{90}), 1.0),
                at(juce::MidiMessage::noteOff(1, 60), 2.0)})});

    REQUIRE(contents.has_value());
    CHECK(contents->tracks[0].events ==
          std::vector<analysis::NoteEvent>{{.startBeats = 1.0, .durationBeats = 1.0, .note = 60, .velocity = 90}});
}

TEST_CASE("a later time signature at the same time replaces an earlier one", "[midifile]")
{
    const auto contents =
        read({track({at(juce::MidiMessage::timeSignatureMetaEvent(3, 4), 0.0)}), notes(1, {60}, 0.0, 1.0),
              track({at(juce::MidiMessage::timeSignatureMetaEvent(6, 8), 0.0)})});

    REQUIRE(contents.has_value());
    CHECK(contents->meter == theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}});
}

TEST_CASE("a file without time signatures has an empty meter", "[midifile]")
{
    const auto contents = read({notes(1, {60}, 0.0, 1.0)});

    REQUIRE(contents.has_value());
    CHECK(contents->meter.changes.empty());
}

TEST_CASE("SMPTE timing is refused", "[midifile]")
{
    const auto contents = read({notes(1, {60}, 0.0, 1.0)}, -25);

    REQUIRE_FALSE(contents.has_value());
    CHECK(contents.error().contains("seconds"));
}

TEST_CASE("a file with only drum notes is refused", "[midifile]")
{
    const auto contents = read({notes(10, {36}, 0.0, 1.0)});

    REQUIRE_FALSE(contents.has_value());
    CHECK(contents.error().contains("no notes"));
}

TEST_CASE("data that is not a MIDI file is refused", "[midifile]")
{
    juce::MemoryInputStream in("not a midi file", 15, false);

    const auto contents = readMidiFile(in);

    REQUIRE_FALSE(contents.has_value());
    CHECK(contents.error() == "Couldn't read this MIDI file.");
}

TEST_CASE("the first midi file in a drop is picked by its extension", "[midifile]")
{
    CHECK(firstMidiFile({"/home/me/riff.wav", "/home/me/RIFF.MIDI", "/home/me/a.mid"}) ==
          juce::File("/home/me/RIFF.MIDI"));
    CHECK(firstMidiFile({"/home/me/a.midi"}) == juce::File("/home/me/a.midi"));
    CHECK_FALSE(firstMidiFile({"/home/me/riff.wav", "/home/me/mid"}).has_value());
}
