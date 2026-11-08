// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "plugin/midi/MidiClip.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

struct TimedMidiEvent
{
    double beat = 0.0;
    juce::MidiMessage message;
};

struct AuditionSnapshot
{
    std::vector<TimedMidiEvent> events;
};

AuditionSnapshot makeAuditionSnapshot(const MidiClip& clip);

// Plays immutable snapshots on the audio thread. A snapshot arrives through an atomic slot and
// leaves through a lock-free list that the message thread empties, so the audio thread never
// allocates, frees or locks.
class AuditionPlayer
{
  public:
    AuditionPlayer() = default;
    ~AuditionPlayer();

    AuditionPlayer(const AuditionPlayer&) = delete;
    AuditionPlayer& operator=(const AuditionPlayer&) = delete;

    void publish(AuditionSnapshot snapshot);
    void requestStop();
    void collectGarbage();

    void prepare(double newSampleRate);
    void process(juce::MidiBuffer& output, std::int32_t numSamples, double bpm);
    [[nodiscard]] bool isPlaying() const { return playing_.load(); }

  private:
    struct Node
    {
        AuditionSnapshot snapshot;
        Node* nextRetired = nullptr;
    };
    static_assert(std::atomic<Node*>::is_always_lock_free);

    void start(Node* node, juce::MidiBuffer& output, double bpm);
    void stop(juce::MidiBuffer& output);
    void emitEventsBefore(std::int64_t blockEnd, juce::MidiBuffer& output);
    void trackSounding(const juce::MidiMessage& message);
    void retire(Node* node);
    void releaseSoundingNotes(juce::MidiBuffer& output);

    std::atomic<Node*> pending_{nullptr};
    std::atomic<Node*> retired_{nullptr};
    std::atomic<bool> stopRequested_{false};
    std::atomic<bool> playing_{false};

    Node* current_ = nullptr;
    std::array<std::uint8_t, theory::kMidiNoteCount> sounding_{};
    double sampleRate_ = 44100.0;
    double playbackBpm_ = kFallbackBpm;
    std::int64_t position_ = 0;
    std::size_t nextEvent_ = 0;
};

} // namespace guitarcomposer::plugin
