// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/audio/SectionTimeline.h"
#include "plugin/audio/SectionTransport.h"
#include "plugin/audio/SnapshotExchange.h"
#include "plugin/audio/SoundingNotes.h"

#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <optional>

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
    /// Safe to read from any thread.
    [[nodiscard]] std::optional<double> playingBeat() const;

  private:
    /// Returns the kept notes whose chord starts at \p beat, so the range doesn't strike them again.
    NoteSet moveTo(juce::MidiBuffer& output, const SectionTimeline& timeline, double beat);
    void emitRange(juce::MidiBuffer& output, const SectionTimeline& timeline, BeatRange range, std::int32_t numSamples,
                   bool loop, NoteSet heldAtStart);

    SnapshotExchange<SectionTimeline> timeline_;
    std::atomic<bool> playRequested_{false};
    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> playing_{false};
    std::atomic<double> playingBeat_{0.0};
    static_assert(std::atomic<double>::is_always_lock_free);

    SectionTransport transport_;
    SoundingNotes notes_;
    double sampleRate_ = 44100.0;
};

} // namespace guitarcomposer::plugin
