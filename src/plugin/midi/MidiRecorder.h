// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/session/Recording.h"
#include "engine/theory/Constants.h"
#include "plugin/audio/SectionTransport.h"
#include "plugin/midi/MidiClip.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

/// Only the audio thread may hand in MIDI or end all held notes.
/// A take can start at any beat, because the clock keeps counting between takes.
class MidiRecorder
{
  public:
    void prepare(double sampleRate);
    void process(const juce::MidiBuffer& midi, std::int32_t numSamples, const HostTransport& transport);
    void endHeldNotes();

    void start();
    /// Notes still held end with the take.
    session::Recording stop();
    void clearCurrentTake();
    [[nodiscard]] bool isRecording() const { return recording_.load(); }
    /// Call this regularly while recording, because a full queue drops notes.
    /// Returns whether there was anything to collect.
    bool collectPlayedNotes();
    /// Held notes last until now.
    [[nodiscard]] session::Recording currentTake() const;

  private:
    struct NoteChange
    {
        enum class Kind : std::uint8_t
        {
            Press,
            Release,
            ReleaseChannel,
            ReleaseAll
        };

        double clockBeats = 0.0;
        Kind kind = Kind::Press;
        std::int32_t channel = 1;
        std::int32_t note = 0;
        std::int32_t velocity = 0;
        theory::TimeSignature signature{};
        std::optional<double> beatsFromBarLine{};
        bool isFirstAfterHostStop = false;
    };

    static constexpr std::int32_t kQueueSize = 4096;

    static std::optional<NoteChange> changeOf(const juce::MidiMessage& message, double clockBeats);
    void push(const NoteChange& change);
    void discardQueuedChanges();
    std::int32_t applyQueuedChanges();
    void apply(const NoteChange& change);
    void followBarLines(const NoteChange& press);
    void startSignature(const NoteChange& press);
    void followHostPosition(double clockBeats, double beatsFromBarLine);
    [[nodiscard]] double takeBeatsAt(double clockBeats) const;
    std::optional<analysis::NoteEvent>& heldAt(std::int32_t channel, std::int32_t note);
    void release(std::int32_t channel, std::int32_t note, double beats);
    void releaseChannel(std::int32_t channel, double beats);
    void releaseAll(double beats);

    juce::AbstractFifo queue_{kQueueSize};
    std::array<NoteChange, kQueueSize> changes_{};
    std::atomic<bool> recording_{false};
    std::atomic<double> clockBeats_{0.0};
    double sampleRate_ = 44100.0;
    bool hostWasPlaying_ = false;
    bool hostStoppedSinceLastPress_ = false;

    std::array<std::optional<analysis::NoteEvent>, kChannelNoteCount> held_{};
    session::Recording take_;
    double clockOffsetBeats_ = 0.0;
    std::optional<double> lastPressBeats_;
    // The audio thread must never wait for this lock.
    mutable juce::CriticalSection takeLock_;
};

} // namespace guitarcomposer::plugin
