// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"
#include "engine/theory/Pitch.h"

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr int kMinStrings = 4;
inline constexpr int kMaxStrings = 8;
inline constexpr int kFretLimit = 24;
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

    [[nodiscard]] int stringCount() const { return static_cast<int>(strings.size()); }
    [[nodiscard]] int openMidi(int string) const;
    [[nodiscard]] std::vector<int> intervals() const;

    bool operator==(const Tuning&) const = default;
};

Tuning standardTuning();
std::string stringCountError();

// Reads space-separated pitches such as "D2 A2 D3 G3 A3 D4", thickest string first.
std::expected<Tuning, theory::ParseError> parseTuning(std::string_view text);
std::string formatTuning(const Tuning& tuning, theory::Accidentals accidentals = theory::Accidentals::Ascii);

} // namespace guitarcomposer::guitar
