// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/NoteMerge.h"

#include "MidiPitches.h"
#include "plugin/midi/MidiClip.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <format>
#include <set>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

constexpr std::int32_t kChannel = 1;
constexpr juce::uint8 kVelocity = 100;
constexpr std::int32_t kSustainPedal = 64;
constexpr std::int32_t kPedalDown = 127;
constexpr std::int32_t kBendUp = 9000;
constexpr juce::uint8 kSysExDataByte = 1;

struct Event
{
    std::int32_t sample = 0;
    bool on = false;
    std::int32_t note = 0;

    bool operator==(const Event&) const = default;
};

juce::MidiMessage on(const std::int32_t note)
{
    return juce::MidiMessage::noteOn(kChannel, note, kVelocity);
}

juce::MidiMessage off(const std::int32_t note)
{
    return juce::MidiMessage::noteOff(kChannel, note);
}

struct Merge
{
    juce::MidiBuffer& source(const NoteSource from) { return sources[static_cast<std::size_t>(from)]; }

    juce::MidiBuffer run()
    {
        juce::MidiBuffer output;
        merge.merge(source(NoteSource::Input), source(NoteSource::Section), source(NoteSource::Audition), output);
        for (auto& buffer : sources)
        {
            buffer.clear();
        }
        return output;
    }

    NoteMerge merge;
    std::array<juce::MidiBuffer, kNoteSourceCount> sources;
};

std::vector<Event> notesIn(const juce::MidiBuffer& buffer)
{
    std::vector<Event> events;
    for (const auto metadata : buffer)
    {
        const auto message = metadata.getMessage();
        if (message.isNoteOnOrOff())
        {
            events.push_back(
                {.sample = metadata.samplePosition, .on = message.isNoteOn(), .note = message.getNoteNumber()});
        }
    }
    return events;
}

std::set<std::int32_t> channelsSilencedIn(const juce::MidiBuffer& buffer)
{
    std::set<std::int32_t> channels;
    for (const auto metadata : buffer)
    {
        if (const auto message = metadata.getMessage(); message.isAllNotesOff())
        {
            channels.insert(message.getChannel());
        }
    }
    return channels;
}

} // namespace

template <> struct Catch::StringMaker<Event>
{
    static std::string convert(const Event& event)
    {
        return std::format("{} {} {}", event.sample, event.on ? "on" : "off", event.note);
    }
};

TEST_CASE("notes from one source pass through", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.source(NoteSource::Section).addEvent(off(kC4), 100);

    CHECK(notesIn(merge.run()) ==
          std::vector<Event>{{.sample = 0, .on = true, .note = kC4}, {.sample = 100, .on = false, .note = kC4}});
}

TEST_CASE("another source restrikes a held note and its note-off is dropped", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.source(NoteSource::Audition).addEvent(on(kC4), 10);
    merge.source(NoteSource::Audition).addEvent(off(kC4), 20);

    CHECK(notesIn(merge.run()) == std::vector<Event>{{.sample = 0, .on = true, .note = kC4},
                                                     {.sample = 10, .on = false, .note = kC4},
                                                     {.sample = 10, .on = true, .note = kC4}});
}

TEST_CASE("the last source to let go sends the note-off", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.source(NoteSource::Audition).addEvent(on(kC4), 10);
    merge.source(NoteSource::Audition).addEvent(off(kC4), 20);
    merge.source(NoteSource::Section).addEvent(off(kC4), 30);

    CHECK(notesIn(merge.run()).back() == Event{.sample = 30, .on = false, .note = kC4});
}

TEST_CASE("a note-off from a source that holds nothing is dropped", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.run();
    merge.source(NoteSource::Input).addEvent(off(kC4), 5);

    CHECK(notesIn(merge.run()).empty());
}

TEST_CASE("a later note-off from another source keeps a restruck note on", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.run();
    merge.source(NoteSource::Section).addEvent(off(kC4), 100);
    merge.source(NoteSource::Audition).addEvent(on(kC4), 50);

    CHECK(notesIn(merge.run()) ==
          std::vector<Event>{{.sample = 50, .on = false, .note = kC4}, {.sample = 50, .on = true, .note = kC4}});
}

TEST_CASE("a note played after all notes off ends with its own note-off", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.run();
    merge.source(NoteSource::Input).addEvent(juce::MidiMessage::allNotesOff(kChannel), 0);
    merge.run();
    merge.source(NoteSource::Audition).addEvent(on(kC4), 0);
    merge.source(NoteSource::Audition).addEvent(off(kC4), 10);

    CHECK(notesIn(merge.run()) ==
          std::vector<Event>{{.sample = 0, .on = true, .note = kC4}, {.sample = 10, .on = false, .note = kC4}});
}

TEST_CASE("other messages pass through", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Input)
        .addEvent(juce::MidiMessage::controllerEvent(kChannel, kSustainPedal, kPedalDown), 3);
    merge.source(NoteSource::Input).addEvent(juce::MidiMessage::pitchWheel(kChannel, kBendUp), 7);
    merge.source(NoteSource::Input).addEvent(juce::MidiMessage::createSysExMessage(&kSysExDataByte, 1), 9);

    const auto output = merge.run();

    REQUIRE(output.getNumEvents() == 3);
    auto event = output.begin();
    CHECK((*event).getMessage().isControllerOfType(kSustainPedal));
    CHECK((*event).samplePosition == 3);
    ++event;
    CHECK((*event).getMessage().isPitchWheel());
    CHECK((*event).samplePosition == 7);
    ++event;
    CHECK((*event).getMessage().isSysEx());
    CHECK((*event).samplePosition == 9);
}

TEST_CASE("panic silences every channel and drops later note-offs", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 0);
    merge.run();
    juce::MidiBuffer output;

    merge.merge.panic(output);

    CHECK(channelsSilencedIn(output).size() == kMidiChannelCount);
    merge.source(NoteSource::Section).addEvent(off(kC4), 0);
    CHECK(notesIn(merge.run()).empty());
}

TEST_CASE("a note started in the panic block still ends", "[note-merge]")
{
    Merge merge;
    juce::MidiBuffer output;
    merge.merge.panic(output);
    merge.source(NoteSource::Input).addEvent(on(kC4), 200);
    merge.merge.merge(merge.source(NoteSource::Input), merge.source(NoteSource::Section),
                      merge.source(NoteSource::Audition), output);
    merge.source(NoteSource::Input).clear();

    merge.source(NoteSource::Input).addEvent(off(kC4), 0);

    CHECK(notesIn(merge.run()) == std::vector<Event>{{.sample = 0, .on = false, .note = kC4}});
}

TEST_CASE("an all notes off at the same sample goes before a note-on", "[note-merge]")
{
    Merge merge;
    merge.source(NoteSource::Section).addEvent(on(kC4), 10);
    merge.source(NoteSource::Input).addEvent(juce::MidiMessage::allNotesOff(kChannel), 10);

    const auto output = merge.run();

    REQUIRE(output.getNumEvents() == 2);
    CHECK((*output.begin()).getMessage().isAllNotesOff());
    merge.source(NoteSource::Section).addEvent(off(kC4), 0);
    CHECK(notesIn(merge.run()) == std::vector<Event>{{.sample = 0, .on = false, .note = kC4}});
}
