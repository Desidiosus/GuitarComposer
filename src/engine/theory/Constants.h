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

inline constexpr std::int32_t kSecond = 2;
inline constexpr std::int32_t kThird = 3;
inline constexpr std::int32_t kFourth = 4;
inline constexpr std::int32_t kFifth = 5;
inline constexpr std::int32_t kSixth = 6;
inline constexpr std::int32_t kSeventh = 7;
inline constexpr std::int32_t kNinth = 9;
inline constexpr std::int32_t kEleventh = 11;
inline constexpr std::int32_t kThirteenth = 13;

inline constexpr std::array kOmissibleIntervalNumbers{kThird, kFifth};
inline constexpr std::int32_t kFewestChordPitchClasses = 2;

} // namespace guitarcomposer::theory
