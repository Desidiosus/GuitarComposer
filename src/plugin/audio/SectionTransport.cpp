// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionTransport.h"

#include "engine/analysis/Beats.h"
#include "plugin/midi/MidiClip.h"

#include <algorithm>
#include <cmath>

namespace guitarcomposer::plugin
{
namespace
{

double beatsIn(const double seconds, const double bpm)
{
    return seconds * playbackBpm(bpm) / kSecondsPerMinute;
}

double barLineAtOrBefore(const double ppq, const analysis::TimeSignature& signature)
{
    const double barBeats = analysis::barLengthBeats(signature);
    if (barBeats <= 0.0)
    {
        return ppq;
    }
    return analysis::lastGridLineUpTo(ppq + kJumpToleranceBeats, barBeats);
}

double anchorCandidate(const HostTransport& host, const double ppq)
{
    if (host.loopStartPpq && std::abs(ppq - *host.loopStartPpq) <= kJumpToleranceBeats)
    {
        return *host.loopStartPpq;
    }
    if (host.barStartPpq && *host.barStartPpq <= ppq + kJumpToleranceBeats)
    {
        return *host.barStartPpq;
    }
    return barLineAtOrBefore(ppq, host.signature);
}

// Hosts can start just before the bar line. An anchor after the start would put the first window below beat 0.
double startAnchor(const HostTransport& host, const double ppq)
{
    return std::min(anchorCandidate(host, ppq), ppq);
}

} // namespace

TransportStep SectionTransport::advance(const HostTransport& host, const TransportCommands commands,
                                        const double blockSeconds, const double lengthBeats, const bool loop)
{
    TransportStep step;
    followCommandsAndHost(host, commands, lengthBeats, loop, step);

    const double blockBeats = beatsIn(blockSeconds, host.bpm);
    const auto window = nextWindow(host, blockBeats, lengthBeats, loop);
    stopAtEnd(window, lengthBeats, loop);
    if (soundsAt(window.fromBeats, lengthBeats, loop))
    {
        step.window = window;
        // The first window after silence can start mid-chord.
        step.chase = step.chase || !hadWindow_;
    }
    hadWindow_ = step.window.has_value();
    moveToEndOf(window, lengthBeats, loop);

    hostWasPlaying_ = host.playing;
    lastPpq_ = host.ppq;
    lastBlockBeats_ = blockBeats;
    lastBlockSeconds_ = blockSeconds;
    return step;
}

void SectionTransport::followCommandsAndHost(const HostTransport& host, const TransportCommands commands,
                                             const double lengthBeats, const bool loop, TransportStep& step)
{
    if (commands.stop)
    {
        stop(step);
    }
    if (commands.play)
    {
        play(host, lengthBeats, loop, step);
    }
    if (host.playing && !hostWasPlaying_)
    {
        startWithHost(host, step);
    }
    else if (!host.playing && hostWasPlaying_)
    {
        stopWithHost(step);
    }
    else if (host.playing && host.ppq && followsHost() && jumped(*host.ppq, host.bpm))
    {
        jumpTo(*host.ppq, step);
    }
}

void SectionTransport::stopAtEnd(const BeatWindow window, const double lengthBeats, const bool loop)
{
    if (mode_ == Mode::Own && (lengthBeats <= 0.0 || (!loop && window.fromBeats >= lengthBeats)))
    {
        mode_ = Mode::Stopped;
    }
}

void SectionTransport::moveToEndOf(const BeatWindow window, const double lengthBeats, const bool loop)
{
    if (mode_ == Mode::Stopped)
    {
        return;
    }
    position_ = window.toBeats;
    if (loop && lengthBeats > 0.0 && position_ > lengthBeats)
    {
        wrapBy(analysis::lastGridLineUpTo(position_, lengthBeats));
    }
}

double SectionTransport::position() const
{
    return position_;
}

bool SectionTransport::sounding(const double lengthBeats, const bool loop) const
{
    return soundsAt(position_, lengthBeats, loop);
}

void SectionTransport::stop(TransportStep& step)
{
    if (mode_ == Mode::Own)
    {
        mode_ = Mode::Stopped;
    }
    else if (mode_ == Mode::Host)
    {
        mode_ = Mode::Silenced;
    }
    step.releaseAll = true;
}

void SectionTransport::play(const HostTransport& host, const double lengthBeats, const bool loop, TransportStep& step)
{
    if (host.playing)
    {
        if (!loop && position_ >= lengthBeats)
        {
            restartAt(host.ppq.value_or(0.0), host.ppq);
        }
        mode_ = Mode::Host;
    }
    else
    {
        mode_ = Mode::Own;
        restartAt(0.0, std::nullopt);
    }
    step.releaseAll = true;
    step.chase = true;
}

void SectionTransport::startWithHost(const HostTransport& host, TransportStep& step)
{
    mode_ = Mode::Host;
    restartAt(host.ppq ? startAnchor(host, *host.ppq) : 0.0, host.ppq);
    step.releaseAll = true;
    step.chase = true;
}

void SectionTransport::stopWithHost(TransportStep& step)
{
    if (followsHost())
    {
        mode_ = Mode::Stopped;
        step.releaseAll = true;
    }
}

void SectionTransport::jumpTo(const double ppq, TransportStep& step)
{
    restartAt(ppq, ppq);
    if (mode_ == Mode::Silenced)
    {
        return;
    }
    step.releaseAll = true;
    step.chase = true;
}

void SectionTransport::restartAt(const double anchor, const std::optional<double> ppq)
{
    anchor_ = anchor;
    position_ = ppq ? *ppq - anchor : 0.0;
}

bool SectionTransport::followsHost() const
{
    return mode_ == Mode::Host || mode_ == Mode::Silenced;
}

// A tempo change inside the last block moves the DAW by an amount between the old and the new tempo.
bool SectionTransport::jumped(const double ppq, const double bpm) const
{
    if (!lastPpq_)
    {
        return true;
    }
    const double newTempoBeats = beatsIn(lastBlockSeconds_, bpm);
    const double earliest = *lastPpq_ + std::min(lastBlockBeats_, newTempoBeats) - kJumpToleranceBeats;
    const double latest = *lastPpq_ + std::max(lastBlockBeats_, newTempoBeats) + kJumpToleranceBeats;
    return ppq < earliest || ppq > latest;
}

// Each window starts where the last one ended. Starting from the host's ppq would leave rounding gaps or
// overlaps at block boundaries.
BeatWindow SectionTransport::nextWindow(const HostTransport& host, const double blockBeats, const double lengthBeats,
                                        const bool loop)
{
    BeatWindow window{.fromBeats = position_, .toBeats = position_ + blockBeats};
    if (host.ppq && followsHost())
    {
        window.toBeats = std::max(*host.ppq - anchor_ + blockBeats, window.fromBeats);
    }
    if (loop && lengthBeats > 0.0 && window.fromBeats >= lengthBeats)
    {
        const double wrapBeats = analysis::lastGridLineUpTo(window.fromBeats, lengthBeats);
        wrapBy(wrapBeats);
        window.fromBeats -= wrapBeats;
        window.toBeats -= wrapBeats;
    }
    return window;
}

void SectionTransport::wrapBy(const double beats)
{
    anchor_ += beats;
    position_ -= beats;
}

bool SectionTransport::soundsAt(const double beat, const double lengthBeats, const bool loop) const
{
    if (mode_ == Mode::Own)
    {
        return true;
    }
    return mode_ == Mode::Host && lengthBeats > 0.0 && (loop || beat < lengthBeats);
}

} // namespace guitarcomposer::plugin
