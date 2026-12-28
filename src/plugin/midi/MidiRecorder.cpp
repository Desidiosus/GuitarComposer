// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiRecorder.h"

#include "plugin/audio/RawSignature.h"
#include "plugin/audio/Tempo.h"
#include "plugin/midi/ChannelMessage.h"

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <tuple>
#include <vector>

namespace guitarcomposer::plugin
{
namespace
{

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
    if (recording_.load())
    {
        for (const auto event : midi | std::views::filter(isChannelMessage))
        {
            if (auto change = changeOf(event.getMessage(), clock + event.samplePosition * beatsPerSample))
            {
                change->signature = transport.signature;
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
        push({.beats = clockBeats_.load(), .kind = NoteChange::Kind::ReleaseAll});
    }
}

std::optional<MidiRecorder::NoteChange> MidiRecorder::changeOf(const juce::MidiMessage& message, const double beats)
{
    if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        return NoteChange{.beats = beats, .kind = NoteChange::Kind::ReleaseChannel, .channel = message.getChannel()};
    }
    if (message.isNoteOn())
    {
        return NoteChange{.beats = beats,
                          .kind = NoteChange::Kind::Press,
                          .channel = message.getChannel(),
                          .note = message.getNoteNumber(),
                          .velocity = message.getVelocity()};
    }
    if (message.isNoteOff())
    {
        return NoteChange{.beats = beats,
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
    if (isRecording())
    {
        return;
    }
    discardQueuedChanges();
    recording_.store(true);
}

session::Recording MidiRecorder::stop()
{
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
    discardQueuedChanges();
    take_ = {};
    held_.fill(std::nullopt);
}

bool MidiRecorder::collectPlayedNotes()
{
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
    switch (change.kind)
    {
    case NoteChange::Kind::Press:
        followSignature(change);
        release(change.channel, change.note, change.beats);
        heldAt(change.channel, change.note) =
            analysis::NoteEvent{.startBeats = change.beats, .note = change.note, .velocity = change.velocity};
        break;
    case NoteChange::Kind::Release:
        release(change.channel, change.note, change.beats);
        break;
    case NoteChange::Kind::ReleaseChannel:
        releaseChannel(change.channel, change.beats);
        break;
    case NoteChange::Kind::ReleaseAll:
        releaseAll(change.beats);
        break;
    }
}

void MidiRecorder::followSignature(const NoteChange& press)
{
    auto& meter = take_.meter;
    if (meter.changes.empty() || rawOf(meter.changes.back()) != rawOf(press.signature))
    {
        auto signature = press.signature;
        signature.startBeats = press.beats;
        theory::changeSignature(meter, signature);
    }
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
    auto take = take_;
    const double now = clockBeats_.load();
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
