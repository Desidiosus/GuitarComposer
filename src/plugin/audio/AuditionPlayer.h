// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/audio/SnapshotExchange.h"
#include "plugin/audio/SoundingNotes.h"
#include "plugin/audio/Tempo.h"
#include "plugin/midi/MidiClip.h"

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

using AuditionId = std::uint64_t;

/// Snapshots arrive through an atomic slot and the message thread frees old ones, so the audio thread never
/// allocates, frees or locks.
class AuditionPlayer
{
  public:
    AuditionPlayer() = default;

    AuditionPlayer(const AuditionPlayer&) = delete;
    AuditionPlayer& operator=(const AuditionPlayer&) = delete;

    AuditionId publish(AuditionSnapshot snapshot);
    void requestStop();
    /// Safe to call from any thread. An audition the audio thread hasn't started yet counts as playing.
    [[nodiscard]] bool playing(AuditionId id) const;
    void collectGarbage();

    void prepare(double newSampleRate);
    void process(juce::MidiBuffer& output, std::int32_t numSamples, double bpm);

  private:
    struct Published
    {
        AuditionSnapshot snapshot;
        AuditionId id;
    };

    void start(juce::MidiBuffer& output, double bpm);
    void stop(juce::MidiBuffer& output);
    [[nodiscard]] bool hasEventsLeft() const;
    void emitEventsBefore(std::int64_t blockEnd, juce::MidiBuffer& output);
    void emit(juce::MidiBuffer& output, const juce::MidiMessage& message, std::int32_t sample);
    void markEnded();

    SnapshotExchange<Published> published_;
    std::atomic<bool> stopRequested_{false};
    AuditionId lastPublished_ = 0;
    std::atomic<AuditionId> lastEnded_{0};
    static_assert(std::atomic<AuditionId>::is_always_lock_free);

    SoundingNotes notes_;
    double sampleRate_ = 44100.0;
    double bpm_ = kFallbackBpm;
    std::int64_t position_ = 0;
    std::size_t nextEvent_ = 0;
};

} // namespace guitarcomposer::plugin
