// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/HeldNotes.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

constexpr std::int32_t kChannel = 1;
constexpr juce::uint8 kVelocity = 100;

juce::MidiBuffer bufferOf(const std::initializer_list<juce::MidiMessage> messages)
{
    juce::MidiBuffer buffer;
    std::int32_t sample = 0;
    for (const auto& message : messages)
    {
        buffer.addEvent(message, sample++);
    }
    return buffer;
}

juce::MidiMessage noteOn(const std::int32_t note)
{
    return juce::MidiMessage::noteOn(kChannel, note, kVelocity);
}

juce::MidiMessage noteOff(const std::int32_t note)
{
    return juce::MidiMessage::noteOff(kChannel, note);
}

std::vector<std::int32_t> heldIn(const HeldNotes& notes)
{
    std::vector<std::int32_t> held;
    const auto snapshot = notes.snapshot();
    for (std::size_t note = 0; note < snapshot.size(); ++note)
    {
        if (snapshot[note])
        {
            held.push_back(static_cast<std::int32_t>(note));
        }
    }
    return held;
}

} // namespace

TEST_CASE("a note is held from its note on until its note off", "[heldnotes]")
{
    HeldNotes notes;
    notes.track(bufferOf({noteOn(60)}));
    CHECK(heldIn(notes) == std::vector{60});

    notes.track(bufferOf({noteOff(60)}));
    CHECK(heldIn(notes).empty());
}

TEST_CASE("notes stay held across buffers in both halves of the range", "[heldnotes]")
{
    HeldNotes notes;
    notes.track(bufferOf({noteOn(40), noteOn(100)}));
    notes.track(bufferOf({noteOn(64)}));
    notes.track(bufferOf({noteOff(40)}));

    CHECK(heldIn(notes) == std::vector{64, 100});
}

TEST_CASE("all notes off in the input releases every held note", "[heldnotes]")
{
    HeldNotes notes;
    notes.track(bufferOf({noteOn(60), noteOn(100), juce::MidiMessage::allNotesOff(kChannel), noteOn(67)}));

    CHECK(heldIn(notes) == std::vector{67});
}

TEST_CASE("releasing all notes clears every held note", "[heldnotes]")
{
    HeldNotes notes;
    notes.track(bufferOf({noteOn(0), noteOn(127)}));
    notes.releaseAll();

    CHECK(heldIn(notes).empty());
}
