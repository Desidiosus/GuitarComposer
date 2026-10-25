// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <vector>

namespace guitarcomposer::analysis
{

inline constexpr int kCommonTimeBeats = 4;
inline constexpr int kQuarterNoteValue = 4;

struct TimeSignature
{
    double start = 0.0;
    int numerator = kCommonTimeBeats;
    int denominator = kQuarterNoteValue;

    bool operator==(const TimeSignature&) const = default;
};

// Changes are in start order. Default meter is 4/4.
struct Meter
{
    std::vector<TimeSignature> changes;

    bool operator==(const Meter&) const = default;
};

// Bar and beat count from 1. The beat is in the time signature's beat unit, so the second
// eighth of a 6/8 bar is beat 2.
struct BarPosition
{
    int bar = 1;
    double beat = 1.0;

    bool operator==(const BarPosition&) const = default;
};

BarPosition barPosition(const Meter& meter, double beat);

} // namespace guitarcomposer::analysis
