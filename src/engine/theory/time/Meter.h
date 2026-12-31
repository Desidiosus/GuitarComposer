// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/math/FloatCompare.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::theory
{

inline constexpr std::int32_t kCommonTimeBeats = 4;
inline constexpr std::int32_t kQuarterNoteValue = 4;
inline constexpr std::int32_t kMaxNumerator = 32;
inline constexpr std::int32_t kMaxDenominator = 32;

struct TimeSignature
{
    double startBeats = 0.0;
    std::int32_t numerator = kCommonTimeBeats;
    std::int32_t denominator = kQuarterNoteValue;

    bool operator==(const TimeSignature& other) const
    {
        return math::almostEqual(startBeats, other.startBeats) && numerator == other.numerator &&
               denominator == other.denominator;
    }
};

inline constexpr TimeSignature kLongestBarSignature{.numerator = kMaxNumerator, .denominator = 1};

/// Changes are in start order. Default meter is 4/4.
struct Meter
{
    std::vector<TimeSignature> changes;

    bool operator==(const Meter&) const = default;
};

/// Counted from 1
struct BarPosition
{
    std::int32_t bar = 1;
    /// In the time signature's beat unit, such as eighths in 6/8
    double beatInBar = 1.0;

    bool operator==(const BarPosition& other) const
    {
        return bar == other.bar && math::almostEqual(beatInBar, other.beatInBar);
    }
};

struct BarStart
{
    /// Counted from 1
    std::int32_t bar = 1;
    double beats = 0.0;
};

bool isValid(const TimeSignature& signature);
bool isValid(const Meter& meter);
BarPosition barPosition(const Meter& meter, double beat);
BarStart barStartAt(const Meter& meter, double beat);
double barStartBeats(const Meter& meter, std::int32_t barNumber);
bool isOnBarLine(const Meter& meter, double beat);
/// A \p beat on a bar line is its own next bar line.
double nextBarLine(const Meter& meter, double beat);
/// \p from must be on a bar line.
bool spansWholeBar(const Meter& meter, double from, double to);
TimeSignature signatureAt(const Meter& meter, double beat);
/// Drops the changes that start at \p signature or after it.
void changeSignature(Meter& meter, const TimeSignature& signature);
double barLengthInBeats(const TimeSignature& signature);
double barLengthInBeatsAt(const Meter& meter, double beat);

} // namespace guitarcomposer::theory
