// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/pitch/PitchClassSet.h"

#include <compare>
#include <cstdint>
#include <set>
#include <span>
#include <vector>

namespace guitarcomposer::analysis
{

struct SoundingNote
{
    double start = 0.0;
    std::int32_t note = 0;
    double end = 0.0;

    [[nodiscard]] double length() const { return end - start; }

    auto operator<=>(const SoundingNote&) const = default;
};

// Shorter than a 32nd note triplet, the fastest notes likely to be played one by one.
inline constexpr double kMaxStrumGapBeats = 0.08;

inline constexpr std::int32_t kTriadPitchClassCount = 3;

double roundedBeats(double beats);
theory::PitchClassSet pitchClassesOf(std::span<const SoundingNote> notes);
std::set<std::int32_t> noteNumbersOf(std::span<const SoundingNote> notes);
bool ringTogether(const SoundingNote& first, const SoundingNote& second);
bool isStrum(std::span<const SoundingNote> struckNotes);
bool isSingleNote(std::span<const SoundingNote> struckNotes);
/// \p notes must be in start order.
std::vector<std::span<const SoundingNote>> notesByOnset(std::span<const SoundingNote> notes);
/// \p notes must be in start order.
std::vector<std::span<const SoundingNote>> notesPlayedTogether(std::span<const SoundingNote> notes);

} // namespace guitarcomposer::analysis
