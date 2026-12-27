// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/NoteMerge.h"

#include "plugin/midi/ChannelMessage.h"

#include <optional>

namespace guitarcomposer::plugin
{

void NoteMerge::merge(const juce::MidiBuffer& input, const juce::MidiBuffer& section, const juce::MidiBuffer& audition,
                      juce::MidiBuffer& output)
{
    std::array<const juce::MidiBuffer*, kNoteSourceCount> sources{};
    sources[static_cast<std::size_t>(NoteSource::Input)] = &input;
    sources[static_cast<std::size_t>(NoteSource::Section)] = &section;
    sources[static_cast<std::size_t>(NoteSource::Audition)] = &audition;
    std::array<juce::MidiBufferIterator, kNoteSourceCount> next{};
    for (std::size_t source = 0; source < kNoteSourceCount; ++source)
    {
        next[source] = sources[source]->cbegin();
    }
    while (true)
    {
        std::optional<std::size_t> earliest;
        for (std::size_t source = 0; source < kNoteSourceCount; ++source)
        {
            if (next[source] != sources[source]->cend() &&
                (!earliest || (*next[source]).samplePosition < (*next[*earliest]).samplePosition))
            {
                earliest = source;
            }
        }
        if (!earliest)
        {
            return;
        }
        const auto event = *next[*earliest];
        ++next[*earliest];
        route(static_cast<NoteSource>(*earliest), event, output);
    }
}

void NoteMerge::panic(juce::MidiBuffer& output)
{
    for (std::int32_t channel = 1; channel <= kMidiChannelCount; ++channel)
    {
        output.addEvent(juce::MidiMessage::allNotesOff(channel), 0);
        output.addEvent(juce::MidiMessage::allSoundOff(channel), 0);
    }
    sourceMasks_.fill({});
}

void NoteMerge::route(const NoteSource source, const juce::MidiMessageMetadata& event, juce::MidiBuffer& output)
{
    const std::int32_t sample = event.samplePosition;
    if (!isChannelMessage(event))
    {
        output.addEvent(event.data, event.numBytes, sample);
        return;
    }
    const auto message = event.getMessage();
    const auto index = static_cast<std::size_t>(source);
    if (message.isNoteOn())
    {
        auto& holders = sourceMaskOf(message.getChannel(), message.getNoteNumber());
        if (holders.any())
        {
            output.addEvent(juce::MidiMessage::noteOff(message.getChannel(), message.getNoteNumber()), sample);
        }
        holders.set(index);
        output.addEvent(message, sample);
        return;
    }
    if (message.isNoteOff())
    {
        auto& holders = sourceMaskOf(message.getChannel(), message.getNoteNumber());
        if (!holders.test(index))
        {
            return;
        }
        holders.reset(index);
        if (holders.none())
        {
            output.addEvent(message, sample);
        }
        return;
    }
    if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        releaseChannel(message.getChannel());
    }
    output.addEvent(message, sample);
}

NoteMerge::SourceMask& NoteMerge::sourceMaskOf(const std::int32_t channel, const std::int32_t note)
{
    return sourceMasks_[channelNoteIndex(channel, note)];
}

void NoteMerge::releaseChannel(const std::int32_t channel)
{
    for (std::int32_t note = 0; note < theory::kMidiNoteCount; ++note)
    {
        sourceMaskOf(channel, note).reset();
    }
}

} // namespace guitarcomposer::plugin
