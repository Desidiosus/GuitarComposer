// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/audio/SectionTimeline.h"
#include "plugin/audio/SectionTransport.h"
#include "plugin/audio/SnapshotSlot.h"

#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>

namespace guitarcomposer::plugin
{

class SectionPlayer
{
  public:
    void publish(SectionTimeline timeline);
    void collectGarbage();
    void requestPlay();
    void requestStop();

    void prepare(double newSampleRate);
    void process(juce::MidiBuffer& output, std::int32_t numSamples, const HostTransport& host, bool loop);
    /// Safe to read from any thread.
    [[nodiscard]] bool playing() const;

  private:
    /// Returns the kept notes whose chord starts at \p beat, so the window doesn't strike them again.
    NoteSet moveTo(juce::MidiBuffer& output, const SectionTimeline& timeline, double beat);
    void emitWindow(juce::MidiBuffer& output, const SectionTimeline& timeline, BeatWindow window,
                    std::int32_t numSamples, bool loop, NoteSet heldAtStart);
    void sound(juce::MidiBuffer& output, NoteSet notes);
    void release(juce::MidiBuffer& output, NoteSet notes);
    void startNote(juce::MidiBuffer& output, std::int32_t note, std::int32_t sample);
    void stopNote(juce::MidiBuffer& output, std::int32_t note, std::int32_t sample);

    SnapshotSlot<SectionTimeline> slot_;
    std::atomic<bool> playRequested_{false};
    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> playing_{false};

    SectionTransport transport_;
    NoteSet sounding_{};
    double sampleRate_ = 44100.0;
};

} // namespace guitarcomposer::plugin
