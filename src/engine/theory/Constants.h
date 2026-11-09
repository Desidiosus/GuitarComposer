// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>

namespace guitarcomposer::theory
{

inline constexpr std::int32_t kSemitonesPerOctave = 12;
inline constexpr std::int32_t kSemitonesPerHalfOctave = 6;
inline constexpr std::int32_t kLettersPerOctave = 7;
inline constexpr std::int32_t kFifthsPerSharp = 7;
inline constexpr std::int32_t kNatural = 0;
inline constexpr std::int32_t kSharp = 1;
inline constexpr std::int32_t kFlat = -1;
inline constexpr std::int32_t kDoubleSharp = 2;
inline constexpr std::int32_t kDoubleFlat = -2;
inline constexpr std::int32_t kTripleFlat = -3;

inline constexpr std::int32_t kLowestMidiNote = 0;
inline constexpr std::int32_t kHighestMidiNote = 127;
inline constexpr std::int32_t kMidiNoteCount = kHighestMidiNote + 1;
inline constexpr std::int32_t kMiddleC = 60;
inline constexpr std::int32_t kLowestMidiOctave = -1;
inline constexpr std::int32_t kHighestMidiVelocity = 127;

inline constexpr std::array<std::int32_t, 2> kOmissibleNumbers{3, 5};

} // namespace guitarcomposer::theory
