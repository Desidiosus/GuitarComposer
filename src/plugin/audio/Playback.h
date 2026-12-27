// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/theory/Constants.h"
#include "engine/theory/time/Meter.h"
#include "plugin/audio/AuditionPlayer.h"
#include "plugin/audio/NoteMerge.h"
#include "plugin/audio/PlaybackSettings.h"
#include "plugin/audio/PreviewSynth.h"
#include "plugin/audio/RawSignature.h"
#include "plugin/audio/SectionPlayer.h"
#include "plugin/audio/SectionTimeline.h"
#include "plugin/audio/SectionTransport.h"
#include "plugin/midi/HeldNotes.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/MidiRecorder.h"

#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

/// Only the audio thread may process blocks.
/// Publishing sections, starting auditions, changing settings and using the current take each allow one caller at a
/// time.
class Playback
{
  public:
    Playback();

    /// Must not overlap a block.
    void prepare(double sampleRate);
    /// Replaces \p midi with the output.
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi, const juce::AudioPlayHead* playHead);

    void setSettings(const PlaybackSettings& settings);
    void publishSection(SectionTimeline timeline);
    /// Call this regularly to free old sections and auditions.
    void collectGarbage();

    void playSection();
    void stopSection();
    [[nodiscard]] bool sectionPlaying() const;
    [[nodiscard]] std::optional<double> sectionPlayingBeat() const;

    AuditionId audition(const MidiClip& clip);
    void stopAudition();
    [[nodiscard]] bool auditionPlaying(AuditionId id) const;

    void panic();

    [[nodiscard]] double tempo() const;
    [[nodiscard]] theory::TimeSignature timeSignature() const;
    [[nodiscard]] std::array<bool, theory::kMidiNoteCount> heldInputNotes() const;

    void startRecording();
    /// Notes still held end with the take.
    std::vector<analysis::NoteEvent> stopRecording();
    void clearCurrentTake();
    [[nodiscard]] bool isRecording() const;
    /// Call this regularly while recording, because a full queue drops notes.
    /// Returns whether there was anything to collect.
    bool collectPlayedNotes();
    /// Held notes last until now.
    [[nodiscard]] std::vector<analysis::NoteEvent> currentTake() const;

  private:
    using HostPosition = juce::Optional<juce::AudioPlayHead::PositionInfo>;

    void storeHostTempoAndSignature(const HostPosition& position);
    [[nodiscard]] HostTransport followedTransport(const HostPosition& position) const;
    [[nodiscard]] double hostBpm() const;
    void silenceAll(juce::MidiBuffer& output);
    void renderPreview(juce::AudioBuffer<float>& audio, const juce::MidiBuffer& midi);

    SectionPlayer sectionPlayer_;
    AuditionPlayer auditionPlayer_;
    NoteMerge noteMerge_;
    PreviewSynth synth_;
    HeldNotes heldNotes_;
    MidiRecorder recorder_;
    std::optional<SectionTimeline> publishedTimeline_;

    juce::MidiBuffer inputMidi_;
    juce::MidiBuffer sectionMidi_;
    juce::MidiBuffer auditionMidi_;
    bool previewWasOn_ = false;

    std::atomic<bool> panicRequested_{false};
    std::atomic<bool> followHost_;
    std::atomic<double> internalBpm_;
    std::atomic<RawSignature> internalSignature_;
    std::atomic<bool> loopSection_;
    std::atomic<bool> previewSound_;
    std::atomic<double> lastHostBpm_{0.0};
    std::atomic<RawSignature> lastHostSignature_{};
    static_assert(std::atomic<double>::is_always_lock_free);
    static_assert(std::atomic<RawSignature>::is_always_lock_free);
};

} // namespace guitarcomposer::plugin
