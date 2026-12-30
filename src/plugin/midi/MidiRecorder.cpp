// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiRecorder.h"

#include "engine/theory/time/Beats.h"
#include "plugin/audio/RawSignature.h"
#include "plugin/audio/Tempo.h"
#include "plugin/midi/ChannelMessage.h"

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{
namespace
{

// Covers a tempo or time signature that changes inside an audio block.
constexpr double kBarLineToleranceBeats = 0.25;

void sortByStart(std::vector<analysis::NoteEvent>& notes)
{
    std::ranges::sort(notes, {},
                      [](const analysis::NoteEvent& note) { return std::tuple(note.startBeats, note.note); });
}

void addEndedNote(std::vector<analysis::NoteEvent>& notes, analysis::NoteEvent held, const double endBeats)
{
    if (endBeats > held.startBeats)
    {
        held.durationBeats = endBeats - held.startBeats;
        notes.push_back(held);
    }
}

} // namespace

void MidiRecorder::prepare(const double sampleRate)
{
    sampleRate_ = sampleRate;
}

void MidiRecorder::process(const juce::MidiBuffer& midi, const std::int32_t numSamples, const HostTransport& transport)
{
    const double clock = clockBeats_.load();
    const double beatsPerSample = transport.bpm / (kSecondsPerMinute * sampleRate_);
    hostStoppedSinceLastPress_ = hostStoppedSinceLastPress_ || (hostWasPlaying_ && !transport.playing);
    hostWasPlaying_ = transport.playing;
    if (recording_.load())
    {
        for (const auto event : midi | std::views::filter(isChannelMessage))
        {
            const double beatsIntoBlock = event.samplePosition * beatsPerSample;
            if (auto change = changeOf(event.getMessage(), clock + beatsIntoBlock))
            {
                if (change->kind == NoteChange::Kind::Press)
                {
                    change->signature = transport.signature;
                    change->beatsFromBarLine = beatsFromBarLine(transport, beatsIntoBlock);
                    change->isFirstAfterHostStop = std::exchange(hostStoppedSinceLastPress_, false);
                }
                push(*change);
            }
        }
    }
    clockBeats_.store(clock + numSamples * beatsPerSample);
}

void MidiRecorder::endHeldNotes()
{
    if (recording_.load())
    {
        push({.clockBeats = clockBeats_.load(), .kind = NoteChange::Kind::ReleaseAll});
    }
}

std::optional<MidiRecorder::NoteChange> MidiRecorder::changeOf(const juce::MidiMessage& message,
                                                               const double clockBeats)
{
    if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        return NoteChange{
            .clockBeats = clockBeats, .kind = NoteChange::Kind::ReleaseChannel, .channel = message.getChannel()};
    }
    if (message.isNoteOn())
    {
        return NoteChange{.clockBeats = clockBeats,
                          .kind = NoteChange::Kind::Press,
                          .channel = message.getChannel(),
                          .note = message.getNoteNumber(),
                          .velocity = message.getVelocity()};
    }
    if (message.isNoteOff())
    {
        return NoteChange{.clockBeats = clockBeats,
                          .kind = NoteChange::Kind::Release,
                          .channel = message.getChannel(),
                          .note = message.getNoteNumber()};
    }
    return std::nullopt;
}

void MidiRecorder::push(const NoteChange& change)
{
    // The audio thread can't wait for space in a full queue, so the change is dropped.
    queue_.write(1).forEach([&](const std::int32_t index) { changes_[static_cast<std::size_t>(index)] = change; });
}

void MidiRecorder::discardQueuedChanges()
{
    queue_.read(queue_.getNumReady());
}

void MidiRecorder::start()
{
    const juce::ScopedLock lock(takeLock_);
    if (isRecording())
    {
        return;
    }
    discardQueuedChanges();
    recording_.store(true);
}

session::Recording MidiRecorder::stop()
{
    const juce::ScopedLock lock(takeLock_);
    if (!isRecording())
    {
        return {};
    }
    recording_.store(false);
    applyQueuedChanges();
    auto take = currentTake();
    clearCurrentTake();
    return take;
}

void MidiRecorder::clearCurrentTake()
{
    const juce::ScopedLock lock(takeLock_);
    discardQueuedChanges();
    take_ = {};
    held_.fill(std::nullopt);
    lastPressBeats_.reset();
}

bool MidiRecorder::collectPlayedNotes()
{
    const juce::ScopedLock lock(takeLock_);
    return isRecording() && applyQueuedChanges() > 0;
}

std::int32_t MidiRecorder::applyQueuedChanges()
{
    const auto ready = queue_.read(queue_.getNumReady());
    ready.forEach([&](const std::int32_t index) { apply(changes_[static_cast<std::size_t>(index)]); });
    return ready.blockSize1 + ready.blockSize2;
}

void MidiRecorder::apply(const NoteChange& change)
{
    if (change.kind == NoteChange::Kind::Press)
    {
        followBarLines(change);
    }
    const double beats = takeBeatsAt(change.clockBeats);
    switch (change.kind)
    {
    case NoteChange::Kind::Press:
        release(change.channel, change.note, beats);
        heldAt(change.channel, change.note) =
            analysis::NoteEvent{.startBeats = beats, .note = change.note, .velocity = change.velocity};
        break;
    case NoteChange::Kind::Release:
        release(change.channel, change.note, beats);
        break;
    case NoteChange::Kind::ReleaseChannel:
        releaseChannel(change.channel, beats);
        break;
    case NoteChange::Kind::ReleaseAll:
        releaseAll(beats);
        break;
    }
}

void MidiRecorder::followBarLines(const NoteChange& press)
{
    const auto& signatures = take_.meter.changes;
    if (signatures.empty() || press.isFirstAfterHostStop || rawOf(signatures.back()) != rawOf(press.signature))
    {
        startSignature(press);
    }
    else if (press.beatsFromBarLine)
    {
        followHostPosition(press.clockBeats, *press.beatsFromBarLine);
    }
    lastPressBeats_ = takeBeatsAt(press.clockBeats);
}

void MidiRecorder::startSignature(const NoteChange& press)
{
    const double beats = takeBeatsAt(press.clockBeats);
    const double beatsFromBarLine = press.beatsFromBarLine.value_or(0.0);
    auto signature = press.signature;
    signature.startBeats = beats - beatsFromBarLine;
    if (lastPressBeats_ && signature.startBeats < *lastPressBeats_ - kBarLineToleranceBeats)
    {
        signature.startBeats = beats;
        clockOffsetBeats_ += beatsFromBarLine;
    }
    theory::changeSignature(take_.meter, signature);
}

void MidiRecorder::followHostPosition(const double clockBeats, const double beatsFromBarLine)
{
    const auto& signature = take_.meter.changes.back();
    const double beatsToHostPosition = signature.startBeats + beatsFromBarLine - takeBeatsAt(clockBeats);
    const double wholeBarBeats =
        theory::lastGridLineUpTo(beatsToHostPosition + kBarLineToleranceBeats, theory::barLengthInBeats(signature));
    clockOffsetBeats_ += beatsToHostPosition - wholeBarBeats;
}

double MidiRecorder::takeBeatsAt(const double clockBeats) const
{
    return clockBeats + clockOffsetBeats_;
}

std::optional<analysis::NoteEvent>& MidiRecorder::heldAt(const std::int32_t channel, const std::int32_t note)
{
    return held_[channelNoteIndex(channel, note)];
}

void MidiRecorder::release(const std::int32_t channel, const std::int32_t note, const double beats)
{
    auto& held = heldAt(channel, note);
    if (!held)
    {
        return;
    }
    addEndedNote(take_.notes, *held, beats);
    held.reset();
}

void MidiRecorder::releaseChannel(const std::int32_t channel, const double beats)
{
    for (std::int32_t note = 0; note < theory::kMidiNoteCount; ++note)
    {
        release(channel, note, beats);
    }
}

void MidiRecorder::releaseAll(const double beats)
{
    for (std::int32_t channel = 1; channel <= kMidiChannelCount; ++channel)
    {
        releaseChannel(channel, beats);
    }
}

session::Recording MidiRecorder::currentTake() const
{
    const juce::ScopedLock lock(takeLock_);
    auto take = take_;
    const double now = takeBeatsAt(clockBeats_.load());
    for (const auto& held : held_)
    {
        if (held)
        {
            addEndedNote(take.notes, *held, now);
        }
    }
    sortByStart(take.notes);
    return take;
}

} // namespace guitarcomposer::plugin
