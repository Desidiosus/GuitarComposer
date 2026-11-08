// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/AuditionPlayer.h"

#include <algorithm>
#include <cstdint>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr double kSecondsPerMinute = 60.0;

bool playsBefore(const TimedMidiEvent& a, const TimedMidiEvent& b)
{
    if (a.beat < b.beat || b.beat < a.beat)
    {
        return a.beat < b.beat;
    }
    return a.message.isNoteOff() && !b.message.isNoteOff();
}

} // namespace

AuditionSnapshot makeAuditionSnapshot(const MidiClip& clip)
{
    AuditionSnapshot snapshot;
    const auto chords = timedChords(clip);
    const auto starts = chords | std::views::transform([](const TimedChord& chord) { return chord.span.startBeats; });
    const double firstStart = chords.empty() ? 0.0 : std::ranges::min(starts);
    for (const auto& [notes, span] : chords)
    {
        const double start = span.startBeats - firstStart;
        for (const std::int32_t note : notes)
        {
            snapshot.events.push_back(
                {.beat = start, .message = juce::MidiMessage::noteOn(kClipChannel, note, kClipVelocity)});
            snapshot.events.push_back(
                {.beat = start + span.lengthBeats, .message = juce::MidiMessage::noteOff(kClipChannel, note)});
        }
    }
    std::ranges::stable_sort(snapshot.events, playsBefore);
    return snapshot;
}

AuditionPlayer::~AuditionPlayer()
{
    delete pending_.exchange(nullptr);
    delete current_;
    collectGarbage();
}

void AuditionPlayer::publish(AuditionSnapshot snapshot)
{
    delete pending_.exchange(new Node{.snapshot = std::move(snapshot)});
}

void AuditionPlayer::requestStop()
{
    stopRequested_.store(true);
}

void AuditionPlayer::collectGarbage()
{
    for (auto* node = retired_.exchange(nullptr); node != nullptr;)
    {
        delete std::exchange(node, node->nextRetired);
    }
}

void AuditionPlayer::prepare(const double newSampleRate)
{
    sampleRate_ = newSampleRate;
}

void AuditionPlayer::process(juce::MidiBuffer& output, const std::int32_t numSamples, const double bpm)
{
    if (auto* incoming = pending_.exchange(nullptr))
    {
        start(incoming, output, bpm);
    }
    if (stopRequested_.exchange(false))
    {
        stop(output);
    }
    if (current_ == nullptr || !playing_.load())
    {
        return;
    }

    const std::int64_t blockEnd = position_ + numSamples;
    emitEventsBefore(blockEnd, output);
    position_ = blockEnd;
    if (nextEvent_ >= current_->snapshot.events.size())
    {
        playing_.store(false);
    }
}

void AuditionPlayer::start(Node* node, juce::MidiBuffer& output, const double bpm)
{
    releaseSoundingNotes(output);
    retire(current_);
    current_ = node;
    position_ = 0;
    nextEvent_ = 0;
    playbackBpm_ = bpm > 0.0 ? bpm : kFallbackBpm;
    playing_.store(true);
}

void AuditionPlayer::stop(juce::MidiBuffer& output)
{
    releaseSoundingNotes(output);
    if (current_ != nullptr)
    {
        nextEvent_ = current_->snapshot.events.size();
    }
    playing_.store(false);
}

void AuditionPlayer::emitEventsBefore(const std::int64_t blockEnd, juce::MidiBuffer& output)
{
    const double samplesPerBeat = sampleRate_ * kSecondsPerMinute / playbackBpm_;
    for (const auto& events = current_->snapshot.events; nextEvent_ < events.size(); ++nextEvent_)
    {
        const auto eventSample = static_cast<std::int64_t>(events[nextEvent_].beat * samplesPerBeat);
        if (eventSample >= blockEnd)
        {
            break;
        }

        const auto& message = events[nextEvent_].message;
        output.addEvent(message, static_cast<std::int32_t>(std::max<std::int64_t>(0, eventSample - position_)));
        trackSounding(message);
    }
}

void AuditionPlayer::trackSounding(const juce::MidiMessage& message)
{
    const auto note = static_cast<std::size_t>(message.getNoteNumber());
    if (message.isNoteOn())
    {
        ++sounding_[note];
    }
    else if (message.isNoteOff() && sounding_[note] > 0)
    {
        --sounding_[note];
    }
}

void AuditionPlayer::retire(Node* node)
{
    if (node == nullptr)
    {
        return;
    }

    node->nextRetired = retired_.load();
    while (!retired_.compare_exchange_weak(node->nextRetired, node))
    {
    }
}

void AuditionPlayer::releaseSoundingNotes(juce::MidiBuffer& output)
{
    for (std::size_t note = 0; note < sounding_.size(); ++note)
    {
        for (; sounding_[note] > 0; --sounding_[note])
        {
            output.addEvent(juce::MidiMessage::noteOff(kClipChannel, static_cast<std::int32_t>(note)), 0);
        }
    }
}

} // namespace guitarcomposer::plugin
