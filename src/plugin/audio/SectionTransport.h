// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/time/Meter.h"
#include "plugin/audio/Tempo.h"

#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

inline constexpr double kJumpToleranceBeats = 0.01;

struct HostTransport
{
    bool playing = false;
    std::optional<double> ppq{};
    std::optional<double> barStartPpq{};
    std::optional<double> loopStartPpq{};
    /// Above 0. A host without a tempo gets kFallbackBpm.
    double bpm = kFallbackBpm;
    theory::TimeSignature signature{};
};

std::optional<double> beatsFromBarLine(const HostTransport& host, double beatsIntoBlock);

struct TransportCommands
{
    bool play = false;
    bool stop = false;
};

struct BeatRange
{
    double fromBeats = 0.0;
    double toBeats = 0.0;
};

struct TransportStep
{
    bool releaseAll = false;
    bool chase = false;
    /// toBeats may pass the section length when looping. The player wraps it.
    std::optional<BeatRange> range{};
};

class SectionTransport
{
  public:
    TransportStep advance(const HostTransport& host, TransportCommands commands, double blockSeconds,
                          double lengthBeats, bool loop);
    [[nodiscard]] bool sounding(double lengthBeats, bool loop) const;
    /// Section beat at the start of the next block.
    [[nodiscard]] double position() const;

  private:
    enum class Mode : std::uint8_t
    {
        Stopped,
        Internal,
        Host,
        Silenced
    };

    void followCommandsAndHost(const HostTransport& host, TransportCommands commands, double lengthBeats, bool loop,
                               TransportStep& step);
    void stopAtEnd(BeatRange range, double lengthBeats, bool loop);
    void moveToEndOf(BeatRange range, double lengthBeats, bool loop);
    void stop(TransportStep& step);
    void play(const HostTransport& host, double lengthBeats, bool loop, TransportStep& step);
    void startWithHost(const HostTransport& host, TransportStep& step);
    void stopWithHost(TransportStep& step);
    void jumpTo(double ppq, TransportStep& step);
    void restartAt(double anchor, std::optional<double> ppq);
    [[nodiscard]] bool followsHost() const;
    [[nodiscard]] bool jumped(double ppq, double bpm) const;
    void wrapBy(double beats);
    [[nodiscard]] BeatRange nextRange(const HostTransport& host, double blockBeats, double lengthBeats, bool loop);
    [[nodiscard]] bool soundsAt(double beat, double lengthBeats, bool loop) const;

    Mode mode_ = Mode::Stopped;
    double anchor_ = 0.0;
    double position_ = 0.0;
    std::optional<double> lastPpq_;
    double lastBlockBeats_ = 0.0;
    double lastBlockSeconds_ = 0.0;
    bool hostWasPlaying_ = false;
    bool hadRange_ = false;
};

} // namespace guitarcomposer::plugin
