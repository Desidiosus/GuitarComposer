// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SoundingNotes.h"

#include "plugin/midi/MidiClip.h"

#include <cstddef>

namespace guitarcomposer::plugin
{

void SoundingNotes::start(juce::MidiBuffer& output, const std::int32_t note, const std::int32_t sample)
{
    stop(output, note, sample);
    output.addEvent(juce::MidiMessage::noteOn(kClipChannel, note, kClipVelocity), sample);
    sounding_.set(static_cast<std::size_t>(note));
}

void SoundingNotes::stop(juce::MidiBuffer& output, const std::int32_t note, const std::int32_t sample)
{
    if (!sounding_.test(static_cast<std::size_t>(note)))
    {
        return;
    }
    output.addEvent(juce::MidiMessage::noteOff(kClipChannel, note), sample);
    sounding_.reset(static_cast<std::size_t>(note));
}

void SoundingNotes::start(juce::MidiBuffer& output, const NoteSet notes)
{
    forEachNote(notes, [&](const std::int32_t note) { start(output, note, 0); });
}

void SoundingNotes::stop(juce::MidiBuffer& output, const NoteSet notes)
{
    forEachNote(notes, [&](const std::int32_t note) { stop(output, note, 0); });
}

void SoundingNotes::stopAll(juce::MidiBuffer& output)
{
    stop(output, sounding_);
}

NoteSet SoundingNotes::notes() const
{
    return sounding_;
}

} // namespace guitarcomposer::plugin
