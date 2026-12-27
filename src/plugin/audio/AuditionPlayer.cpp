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
    const auto chords = timedChords(clip);
    const auto starts = chords | std::views::transform([](const TimedChord& chord) { return chord.timing.startBeats; });
    const double firstStart = chords.empty() ? 0.0 : std::ranges::min(starts);
    AuditionSnapshot snapshot{.events = noteEvents(chords)};
    for (auto& event : snapshot.events)
    {
        event.beat -= firstStart;
    }
    std::ranges::stable_sort(snapshot.events, playsBefore);
    return snapshot;
}

AuditionId AuditionPlayer::publish(AuditionSnapshot snapshot)
{
    published_.publish({.snapshot = std::move(snapshot), .id = ++lastPublished_});
    return lastPublished_;
}

void AuditionPlayer::requestStop()
{
    stopRequested_.store(true);
}

bool AuditionPlayer::playing(const AuditionId id) const
{
    return id > lastEnded_.load();
}

void AuditionPlayer::collectGarbage()
{
    published_.collectGarbage();
}

void AuditionPlayer::prepare(const double newSampleRate)
{
    sampleRate_ = newSampleRate;
}

void AuditionPlayer::process(juce::MidiBuffer& output, const std::int32_t numSamples, const double bpm)
{
    if (const auto* accepted = published_.acceptNew())
    {
        lastEnded_.store(accepted->id - 1);
        start(output, bpm);
    }
    if (stopRequested_.exchange(false))
    {
        stop(output);
    }
    if (hasEventsLeft())
    {
        const std::int64_t blockEnd = position_ + numSamples;
        emitEventsBefore(blockEnd, output);
        position_ = blockEnd;
    }
    markEnded();
}

bool AuditionPlayer::hasEventsLeft() const
{
    return published_.current() != nullptr && nextEvent_ < published_.current()->snapshot.events.size();
}

void AuditionPlayer::markEnded()
{
    if (published_.current() != nullptr && !hasEventsLeft())
    {
        lastEnded_.store(published_.current()->id);
    }
}

void AuditionPlayer::start(juce::MidiBuffer& output, const double bpm)
{
    notes_.stopAll(output);
    position_ = 0;
    nextEvent_ = 0;
    bpm_ = bpm;
}

void AuditionPlayer::stop(juce::MidiBuffer& output)
{
    notes_.stopAll(output);
    if (const auto* published = published_.current())
    {
        nextEvent_ = published->snapshot.events.size();
    }
}

void AuditionPlayer::emitEventsBefore(const std::int64_t blockEnd, juce::MidiBuffer& output)
{
    const double samplesPerBeat = sampleRate_ * kSecondsPerMinute / bpm_;
    for (const auto& events = published_.current()->snapshot.events; nextEvent_ < events.size(); ++nextEvent_)
    {
        const auto eventSample = static_cast<std::int64_t>(events[nextEvent_].beat * samplesPerBeat);
        if (eventSample >= blockEnd)
        {
            break;
        }

        const auto sample = static_cast<std::int32_t>(std::max<std::int64_t>(0, eventSample - position_));
        emit(output, events[nextEvent_].message, sample);
    }
}

void AuditionPlayer::emit(juce::MidiBuffer& output, const juce::MidiMessage& message, const std::int32_t sample)
{
    if (message.isNoteOn())
    {
        notes_.start(output, message.getNoteNumber(), sample);
    }
    else
    {
        notes_.stop(output, message.getNoteNumber(), sample);
    }
}

} // namespace guitarcomposer::plugin
