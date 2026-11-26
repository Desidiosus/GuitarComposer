// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "plugin/audio/SnapshotSlot.h"
#include "plugin/audio/Tempo.h"
#include "plugin/midi/MidiClip.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

struct AuditionSnapshot
{
    std::vector<TimedMidiEvent> events;
};

AuditionSnapshot makeAuditionSnapshot(const MidiClip& clip);

/// Snapshots arrive through an atomic slot and the message thread frees old ones, so the audio thread never
/// allocates, frees or locks.
class AuditionPlayer
{
  public:
    AuditionPlayer() = default;

    AuditionPlayer(const AuditionPlayer&) = delete;
    AuditionPlayer& operator=(const AuditionPlayer&) = delete;

    void publish(AuditionSnapshot snapshot);
    void requestStop();
    void collectGarbage();

    void prepare(double newSampleRate);
    void process(juce::MidiBuffer& output, std::int32_t numSamples, double bpm);

  private:
    void start(juce::MidiBuffer& output, double bpm);
    void stop(juce::MidiBuffer& output);
    [[nodiscard]] bool hasEventsLeft() const;
    void emitEventsBefore(std::int64_t blockEnd, juce::MidiBuffer& output);
    void trackSounding(const juce::MidiMessage& message);
    void releaseSoundingNotes(juce::MidiBuffer& output);

    SnapshotSlot<AuditionSnapshot> slot_;
    std::atomic<bool> stopRequested_{false};

    std::array<std::uint8_t, theory::kMidiNoteCount> sounding_{};
    double sampleRate_ = 44100.0;
    double bpm_ = kFallbackBpm;
    std::int64_t position_ = 0;
    std::size_t nextEvent_ = 0;
};

} // namespace guitarcomposer::plugin
