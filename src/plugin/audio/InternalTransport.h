// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "plugin/audio/SectionTransport.h"

#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

inline constexpr double kDefaultInternalBpm = 120.0;
inline constexpr double kMinInternalBpm = 20.0;
inline constexpr double kMaxInternalBpm = 300.0;
inline constexpr std::string_view kTempoUnit = "BPM";

bool isInternalTempo(double bpm);
std::optional<double> parseTempo(std::string_view text);
std::string tempoText(double bpm);
std::optional<analysis::TimeSignature> parseTimeSignature(std::string_view text);
std::string signatureText(const analysis::TimeSignature& signature);

/// With \p followHost off, the DAW's play state and position are dropped.
HostTransport followedTransport(const HostTransport& daw, bool followHost, double internalBpm);

} // namespace guitarcomposer::plugin
