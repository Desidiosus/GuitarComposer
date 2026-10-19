// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace guitarcomposer::theory
{

inline constexpr int kSemitonesPerOctave = 12;
inline constexpr int kSemitonesPerHalfOctave = 6;
inline constexpr int kLettersPerOctave = 7;
inline constexpr int kFifthsPerSharp = 7;
inline constexpr int kNatural = 0;
inline constexpr int kSharp = 1;
inline constexpr int kFlat = -1;
inline constexpr int kDoubleSharp = 2;
inline constexpr int kDoubleFlat = -2;
inline constexpr int kTripleFlat = -3;

inline constexpr int kLowestMidiNote = 0;
inline constexpr int kHighestMidiNote = 127;
inline constexpr int kMidiNoteCount = kHighestMidiNote + 1;
inline constexpr int kMiddleC = 60;
inline constexpr int kLowestMidiOctave = -1;
inline constexpr int kHighestMidiVelocity = 127;

} // namespace guitarcomposer::theory
