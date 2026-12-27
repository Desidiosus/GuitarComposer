// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/Playback.h"

#include "plugin/audio/Tempo.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

// Space for a dense block of notes, because a growing buffer allocates on the audio thread.
constexpr std::int32_t kMidiBufferBytes = 4096;

std::optional<double> toStd(const juce::Optional<double>& value)
{
    return value ? std::optional{*value} : std::nullopt;
}

std::optional<double> loopStartOf(const juce::AudioPlayHead::PositionInfo& position)
{
    const auto loop = position.getLoopPoints();
    return position.getIsLooping() && loop ? std::optional{loop->ppqStart} : std::nullopt;
}

} // namespace

Playback::Playback()
{
    setSettings({});
}

void Playback::prepare(const double sampleRate)
{
    sectionPlayer_.prepare(sampleRate);
    auditionPlayer_.prepare(sampleRate);
    synth_.prepare(sampleRate);
    recorder_.prepare(sampleRate);
    for (auto* buffer : {&inputMidi_, &sectionMidi_, &auditionMidi_})
    {
        buffer->ensureSize(kMidiBufferBytes);
    }
}

void Playback::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi,
                            const juce::AudioPlayHead* playHead)
{
    const juce::ScopedNoDenormals noDenormals;
    audio.clear();
    inputMidi_.clear();
    inputMidi_.swapWith(midi);
    sectionMidi_.clear();
    auditionMidi_.clear();

    if (panicRequested_.exchange(false))
    {
        silenceAll(midi);
    }

    const auto position = playHead == nullptr ? HostPosition{} : playHead->getPosition();
    storeHostTempoAndSignature(position);
    const auto transport = followedTransport(position);
    heldNotes_.track(inputMidi_);
    recorder_.process(inputMidi_, audio.getNumSamples(), transport.bpm);
    sectionPlayer_.process(sectionMidi_, audio.getNumSamples(), transport, loopSection_.load());
    auditionPlayer_.process(auditionMidi_, audio.getNumSamples(), transport.bpm);
    noteMerge_.merge(inputMidi_, sectionMidi_, auditionMidi_, midi);
    renderPreview(audio, midi);
}

void Playback::storeHostTempoAndSignature(const HostPosition& position)
{
    if (!position)
    {
        return;
    }
    if (const auto bpm = position->getBpm())
    {
        lastHostBpm_.store(*bpm);
    }
    if (const auto signature = position->getTimeSignature())
    {
        lastHostSignature_.store({.numerator = signature->numerator, .denominator = signature->denominator});
    }
}

HostTransport Playback::followedTransport(const HostPosition& position) const
{
    if (!followHost_.load())
    {
        return {.bpm = internalBpm_.load()};
    }
    if (!position)
    {
        return {.bpm = hostBpm()};
    }
    return {.playing = position->getIsPlaying(),
            .ppq = toStd(position->getPpqPosition()),
            .barStartPpq = toStd(position->getPpqPositionOfLastBarStart()),
            .loopStartPpq = loopStartOf(*position),
            .bpm = hostBpm(),
            .signature = signatureOf(lastHostSignature_.load())};
}

double Playback::hostBpm() const
{
    return bpmOrFallback(lastHostBpm_.load());
}

void Playback::silenceAll(juce::MidiBuffer& output)
{
    sectionPlayer_.requestStop();
    auditionPlayer_.requestStop();
    heldNotes_.releaseAll();
    recorder_.endHeldNotes();
    noteMerge_.panic(output);
    synth_.allNotesOff();
}

void Playback::renderPreview(juce::AudioBuffer<float>& audio, const juce::MidiBuffer& midi)
{
    const bool previewOn = previewSound_.load();
    if (previewOn != previewWasOn_)
    {
        synth_.allNotesOff();
        previewWasOn_ = previewOn;
    }
    if (previewOn)
    {
        synth_.render(audio, midi);
    }
}

void Playback::setSettings(const PlaybackSettings& settings)
{
    followHost_.store(settings.followHost);
    internalBpm_.store(settings.internalBpm);
    internalSignature_.store(rawOf(settings.internalSignature));
    loopSection_.store(settings.loopSection);
    previewSound_.store(settings.previewSound);
}

void Playback::publishSection(SectionTimeline timeline)
{
    if (timeline == publishedTimeline_)
    {
        return;
    }
    sectionPlayer_.publish(timeline);
    publishedTimeline_ = std::move(timeline);
}

void Playback::collectGarbage()
{
    sectionPlayer_.collectGarbage();
    auditionPlayer_.collectGarbage();
}

void Playback::playSection()
{
    sectionPlayer_.requestPlay();
}

void Playback::stopSection()
{
    sectionPlayer_.requestStop();
}

bool Playback::sectionPlaying() const
{
    return sectionPlayer_.playing();
}

std::optional<double> Playback::sectionPlayingBeat() const
{
    return sectionPlayer_.playingBeat();
}

AuditionId Playback::audition(const MidiClip& clip)
{
    return auditionPlayer_.publish(makeAuditionSnapshot(clip));
}

void Playback::stopAudition()
{
    auditionPlayer_.requestStop();
}

bool Playback::auditionPlaying(const AuditionId id) const
{
    return auditionPlayer_.playing(id);
}

void Playback::panic()
{
    panicRequested_.store(true);
}

double Playback::tempo() const
{
    return followHost_.load() ? hostBpm() : internalBpm_.load();
}

theory::TimeSignature Playback::timeSignature() const
{
    return signatureOf(followHost_.load() ? lastHostSignature_.load() : internalSignature_.load());
}

std::array<bool, theory::kMidiNoteCount> Playback::heldInputNotes() const
{
    return heldNotes_.snapshot();
}

void Playback::startRecording()
{
    recorder_.start();
}

std::vector<analysis::NoteEvent> Playback::stopRecording()
{
    return recorder_.stop();
}

void Playback::clearCurrentTake()
{
    recorder_.clearCurrentTake();
}

bool Playback::isRecording() const
{
    return recorder_.isRecording();
}

bool Playback::collectPlayedNotes()
{
    return recorder_.collectPlayedNotes();
}

std::vector<analysis::NoteEvent> Playback::currentTake() const
{
    return recorder_.currentTake();
}

} // namespace guitarcomposer::plugin
