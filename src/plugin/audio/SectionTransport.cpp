// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionTransport.h"

#include "engine/theory/time/Beats.h"
#include "plugin/audio/Tempo.h"

#include <algorithm>
#include <cmath>

namespace guitarcomposer::plugin
{
namespace
{

double barLineAtOrBefore(const double ppq, const theory::TimeSignature& signature)
{
    const double barBeats = theory::barLengthInBeats(signature);
    if (barBeats <= 0.0)
    {
        return ppq;
    }
    return theory::lastGridLineUpTo(ppq + kJumpToleranceBeats, barBeats);
}

double currentBarLine(const HostTransport& host, const double ppq)
{
    if (host.barStartPpq && *host.barStartPpq <= ppq + kJumpToleranceBeats)
    {
        return *host.barStartPpq;
    }
    return barLineAtOrBefore(ppq, host.signature);
}

double anchorCandidate(const HostTransport& host, const double ppq)
{
    if (host.loopStartPpq && std::abs(ppq - *host.loopStartPpq) <= kJumpToleranceBeats)
    {
        return *host.loopStartPpq;
    }
    return currentBarLine(host, ppq);
}

// Hosts can start just before the bar line. An anchor after the start would put the first range below beat 0.
double startAnchor(const HostTransport& host, const double ppq)
{
    return std::min(anchorCandidate(host, ppq), ppq);
}

} // namespace

std::optional<double> beatsFromBarLine(const HostTransport& host, const double beatsIntoBlock)
{
    if (!host.playing || !host.ppq)
    {
        return std::nullopt;
    }
    const double beatsAtBlockStart = std::max(*host.ppq - currentBarLine(host, *host.ppq), 0.0);
    const double beats = beatsAtBlockStart + beatsIntoBlock;
    // The next bar can start inside the audio block.
    const double lastBarLine = theory::lastGridLineUpTo(beats, theory::barLengthInBeats(host.signature));
    return std::max(beats - lastBarLine, 0.0);
}

TransportStep SectionTransport::advance(const HostTransport& host, const TransportCommands commands,
                                        const double blockSeconds, const double lengthBeats, const bool loop)
{
    TransportStep step;
    followCommandsAndHost(host, commands, lengthBeats, loop, step);

    const double blockBeats = beatsIn(blockSeconds, host.bpm);
    const auto range = nextRange(host, blockBeats, lengthBeats, loop);
    stopAtEnd(range, lengthBeats, loop);
    if (soundsAt(range.fromBeats, lengthBeats, loop))
    {
        step.range = range;
        // The first range after silence can start mid-chord.
        step.chase = step.chase || !hadRange_;
    }
    hadRange_ = step.range.has_value();
    moveToEndOf(range, lengthBeats, loop);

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

void SectionTransport::stopAtEnd(const BeatRange range, const double lengthBeats, const bool loop)
{
    if (mode_ == Mode::Internal && (lengthBeats <= 0.0 || (!loop && range.fromBeats >= lengthBeats)))
    {
        mode_ = Mode::Stopped;
    }
}

void SectionTransport::moveToEndOf(const BeatRange range, const double lengthBeats, const bool loop)
{
    if (mode_ == Mode::Stopped)
    {
        return;
    }
    position_ = range.toBeats;
    if (loop && lengthBeats > 0.0 && position_ > lengthBeats)
    {
        wrapBy(theory::lastGridLineUpTo(position_, lengthBeats));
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
    if (mode_ == Mode::Internal)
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
        mode_ = Mode::Internal;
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

// A tempo change inside the last block moves the host by an amount between the old and the new tempo.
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

// Each range starts where the last one ended. Starting from the host's ppq would leave rounding gaps or
// overlaps at block boundaries.
BeatRange SectionTransport::nextRange(const HostTransport& host, const double blockBeats, const double lengthBeats,
                                      const bool loop)
{
    BeatRange range{.fromBeats = position_, .toBeats = position_ + blockBeats};
    if (host.ppq && followsHost())
    {
        range.toBeats = std::max(*host.ppq - anchor_ + blockBeats, range.fromBeats);
    }
    if (loop && lengthBeats > 0.0 && range.fromBeats >= lengthBeats)
    {
        const double wrapBeats = theory::lastGridLineUpTo(range.fromBeats, lengthBeats);
        wrapBy(wrapBeats);
        range.fromBeats -= wrapBeats;
        range.toBeats -= wrapBeats;
    }
    return range;
}

void SectionTransport::wrapBy(const double beats)
{
    anchor_ += beats;
    position_ -= beats;
}

bool SectionTransport::soundsAt(const double beat, const double lengthBeats, const bool loop) const
{
    if (mode_ == Mode::Internal)
    {
        return true;
    }
    return mode_ == Mode::Host && lengthBeats > 0.0 && (loop || beat < lengthBeats);
}

} // namespace guitarcomposer::plugin
