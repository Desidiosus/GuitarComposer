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
    const auto chords = timedChords(clip);
    const auto starts = chords | std::views::transform([](const TimedChord& chord) { return chord.span.startBeats; });
    const double firstStart = chords.empty() ? 0.0 : std::ranges::min(starts);
    AuditionSnapshot snapshot{.events = noteEvents(chords)};
    for (auto& event : snapshot.events)
    {
        event.beat -= firstStart;
    }
    std::ranges::stable_sort(snapshot.events, playsBefore);
    return snapshot;
}

void AuditionPlayer::publish(AuditionSnapshot snapshot)
{
    slot_.publish(std::move(snapshot));
}

void AuditionPlayer::requestStop()
{
    stopRequested_.store(true);
}

void AuditionPlayer::collectGarbage()
{
    slot_.collectGarbage();
}

void AuditionPlayer::prepare(const double newSampleRate)
{
    sampleRate_ = newSampleRate;
}

void AuditionPlayer::process(juce::MidiBuffer& output, const std::int32_t numSamples, const double bpm)
{
    if (slot_.takeNew() != nullptr)
    {
        start(output, bpm);
    }
    if (stopRequested_.exchange(false))
    {
        stop(output);
    }
    if (!hasEventsLeft())
    {
        return;
    }

    const std::int64_t blockEnd = position_ + numSamples;
    emitEventsBefore(blockEnd, output);
    position_ = blockEnd;
}

bool AuditionPlayer::hasEventsLeft() const
{
    return slot_.current() != nullptr && nextEvent_ < slot_.current()->events.size();
}

void AuditionPlayer::start(juce::MidiBuffer& output, const double bpm)
{
    releaseSoundingNotes(output);
    position_ = 0;
    nextEvent_ = 0;
    playbackBpm_ = playbackBpm(bpm);
}

void AuditionPlayer::stop(juce::MidiBuffer& output)
{
    releaseSoundingNotes(output);
    if (const auto* snapshot = slot_.current())
    {
        nextEvent_ = snapshot->events.size();
    }
}

void AuditionPlayer::emitEventsBefore(const std::int64_t blockEnd, juce::MidiBuffer& output)
{
    const double samplesPerBeat = sampleRate_ * kSecondsPerMinute / playbackBpm_;
    for (const auto& events = slot_.current()->events; nextEvent_ < events.size(); ++nextEvent_)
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
