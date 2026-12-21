// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"
#include "engine/theory/pitch/Pitch.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::int32_t kMinStrings = 4;
inline constexpr std::int32_t kMaxStrings = 8;
inline constexpr std::int32_t kSupportedStringCount = 6;
inline constexpr std::int32_t kFretLimit = 24;
inline constexpr auto kCustomTuningId = "custom";

enum class TuningCategory : std::uint8_t
{
    Standard,
    Open,
    Drop,
    Regular,
    Bass,
    Baritone,
    Extended,
    Other,
    Custom
};

struct Tuning
{
    std::string id;
    std::string name;
    TuningCategory category = TuningCategory::Other;
    std::vector<theory::Pitch> strings;

    [[nodiscard]] std::int32_t stringCount() const { return static_cast<std::int32_t>(strings.size()); }
    [[nodiscard]] std::int32_t openMidi(std::int32_t string) const;
    [[nodiscard]] std::vector<std::int32_t> intervals() const;

    bool operator==(const Tuning&) const = default;
};

Tuning standardTuning();
bool isValidStringCount(std::size_t count);
std::string stringCountError();
bool isSupportedTuning(const Tuning& tuning);
bool sameStringIntervals(const Tuning& first, const Tuning& second);

/// Reads space-separated pitches such as "D2 A2 D3 G3 A3 D4", thickest string first.
std::expected<Tuning, theory::ParseError> parseTuning(std::string_view text);
std::string formatTuning(const Tuning& tuning, theory::Accidentals accidentals = theory::Accidentals::Ascii);

} // namespace guitarcomposer::guitar
