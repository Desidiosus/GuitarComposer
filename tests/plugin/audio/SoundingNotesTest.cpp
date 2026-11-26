// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SoundingNotes.h"

#include "MidiPitches.h"
#include "plugin/midi/MidiClip.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <format>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

struct Event
{
    std::int32_t sample = 0;
    bool on = false;
    std::int32_t note = 0;

    bool operator==(const Event&) const = default;
};

std::vector<Event> eventsIn(const juce::MidiBuffer& buffer)
{
    std::vector<Event> events;
    for (const auto metadata : buffer)
    {
        const auto message = metadata.getMessage();
        REQUIRE(message.getChannel() == kClipChannel);
        events.push_back(
            {.sample = metadata.samplePosition, .on = message.isNoteOn(), .note = message.getNoteNumber()});
    }
    return events;
}

} // namespace

template <> struct Catch::StringMaker<Event>
{
    static std::string convert(const Event& event)
    {
        return std::format("{} {} {}", event.sample, event.on ? "on" : "off", event.note);
    }
};

TEST_CASE("starting a note sends its note-on", "[sounding-notes]")
{
    SoundingNotes notes;
    juce::MidiBuffer output;

    notes.start(output, kC4, 10);

    CHECK(eventsIn(output) == std::vector<Event>{{.sample = 10, .on = true, .note = kC4}});
    CHECK(notes.notes().test(kC4));
}

TEST_CASE("starting a sounding note strikes it again", "[sounding-notes]")
{
    SoundingNotes notes;
    juce::MidiBuffer first;
    notes.start(first, kC4, 10);
    juce::MidiBuffer output;

    notes.start(output, kC4, 20);

    CHECK(eventsIn(output) ==
          std::vector<Event>{{.sample = 20, .on = false, .note = kC4}, {.sample = 20, .on = true, .note = kC4}});
}

TEST_CASE("stopping a silent note sends nothing", "[sounding-notes]")
{
    SoundingNotes notes;
    juce::MidiBuffer output;

    notes.stop(output, kC4, 0);

    CHECK(output.isEmpty());
}

TEST_CASE("stop all releases every sounding note", "[sounding-notes]")
{
    SoundingNotes notes;
    juce::MidiBuffer first;
    notes.start(first, kC4, 0);
    notes.start(first, kE4, 0);
    juce::MidiBuffer output;

    notes.stopAll(output);

    CHECK(eventsIn(output) ==
          std::vector<Event>{{.sample = 0, .on = false, .note = kC4}, {.sample = 0, .on = false, .note = kE4}});
    CHECK(notes.notes().none());
}
