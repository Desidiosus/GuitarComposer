// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <vector>

namespace guitarcomposer::analysis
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

    bool operator==(const TimeSignature&) const = default;
};

// Changes are in start order. Default meter is 4/4.
struct Meter
{
    std::vector<TimeSignature> changes;

    bool operator==(const Meter&) const = default;
};

// Counted from 1
struct BarPosition
{
    std::int32_t bar = 1;
    // In the time signature's beat unit, such as eighths in 6/8
    double beatInBar = 1.0;

    bool operator==(const BarPosition&) const = default;
};

bool isValid(const Meter& meter);
BarPosition barPosition(const Meter& meter, double beat);
TimeSignature signatureAt(const Meter& meter, double beat);
double barLengthBeats(const TimeSignature& signature);

} // namespace guitarcomposer::analysis
