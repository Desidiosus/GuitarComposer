// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionPlayer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

std::int32_t sampleAt(const double beat, const BeatWindow window, const std::int32_t numSamples)
{
    const double windowBeats = window.toBeats - window.fromBeats;
    if (windowBeats <= 0.0)
    {
        return 0;
    }
    const auto sample = static_cast<std::int32_t>(std::lround((beat - window.fromBeats) / windowBeats * numSamples));
    return std::max(0, std::min(sample, numSamples - 1));
}

} // namespace

void SectionPlayer::publish(SectionTimeline timeline)
{
    slot_.publish(std::move(timeline));
}

void SectionPlayer::collectGarbage()
{
    slot_.collectGarbage();
}

void SectionPlayer::requestPlay()
{
    playRequested_.store(true);
}

void SectionPlayer::requestStop()
{
    stopRequested_.store(true);
}

void SectionPlayer::prepare(const double newSampleRate)
{
    sampleRate_ = newSampleRate;
}

bool SectionPlayer::playing() const
{
    return playing_.load();
}

std::optional<double> SectionPlayer::playingBeat() const
{
    if (!playing_.load())
    {
        return std::nullopt;
    }
    return playingBeat_.load();
}

void SectionPlayer::process(juce::MidiBuffer& output, const std::int32_t numSamples, const HostTransport& host,
                            const bool loop)
{
    const TransportCommands commands{.play = playRequested_.exchange(false), .stop = stopRequested_.exchange(false)};
    const bool edited = slot_.takeNew() != nullptr;

    const auto* timeline = slot_.current();
    const double lengthBeats = timeline == nullptr ? 0.0 : timeline->lengthBeats;
    const auto step =
        transport_.advance(host, commands, static_cast<double>(numSamples) / sampleRate_, lengthBeats, loop);
    if (timeline == nullptr || !step.window)
    {
        notes_.stopAll(output);
    }
    else
    {
        NoteSet heldAtStart;
        if (step.chase || edited)
        {
            heldAtStart = moveTo(output, *timeline, step.window->fromBeats);
        }
        else if (step.releaseAll)
        {
            notes_.stopAll(output);
        }
        emitWindow(output, *timeline, *step.window, numSamples, loop, heldAtStart);
    }
    playingBeat_.store(transport_.position());
    playing_.store(transport_.sounding(lengthBeats, loop));
}

NoteSet SectionPlayer::moveTo(juce::MidiBuffer& output, const SectionTimeline& timeline, const double beat)
{
    notes_.stop(output, notes_.notes() & ~notesAt(timeline, beat));
    const NoteSet spanning = notesSpanning(timeline, beat);
    const NoteSet kept = notes_.notes();
    notes_.start(output, spanning & ~kept);
    return kept & ~spanning;
}

void SectionPlayer::emitWindow(juce::MidiBuffer& output, const SectionTimeline& timeline, const BeatWindow window,
                               const std::int32_t numSamples, const bool loop, const NoteSet heldAtStart)
{
    const auto emitPass = [&](const double from, const double to, const double passOffset, const NoteSet held)
    {
        forEachEdge(timeline, from, to,
                    [&](const NoteEdge& edge)
                    {
                        if (edge.on && edge.beat <= window.fromBeats && held.test(static_cast<std::size_t>(edge.note)))
                        {
                            return;
                        }
                        const auto sample = sampleAt(edge.beat + passOffset, window, numSamples);
                        if (edge.on)
                        {
                            notes_.start(output, edge.note, sample);
                        }
                        else
                        {
                            notes_.stop(output, edge.note, sample);
                        }
                    });
    };

    double from = window.fromBeats;
    double windowOffset = 0.0;
    NoteSet held = heldAtStart;
    if (loop && timeline.lengthBeats > 0.0)
    {
        while (window.toBeats - windowOffset > timeline.lengthBeats)
        {
            emitPass(from, timeline.lengthBeats, windowOffset, held);
            held.reset();
            windowOffset += timeline.lengthBeats;
            from = 0.0;
        }
    }
    emitPass(from, window.toBeats - windowOffset, windowOffset, held);
}

} // namespace guitarcomposer::plugin
