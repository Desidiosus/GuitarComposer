// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/Meter.h"

#include <cmath>

namespace guitarcomposer::analysis
{
namespace
{

// Beats come from MIDI ticks divided by the file's resolution, which is not always exact.
constexpr double kTolerance = 1e-9;

double beatLength(const TimeSignature& signature)
{
    return static_cast<double>(kQuarterNoteValue) / signature.denominator;
}

double barLength(const TimeSignature& signature)
{
    return beatLength(signature) * signature.numerator;
}

int barsUntil(const TimeSignature& signature, const double end)
{
    // A change in the middle of a bar starts a new bar.
    return static_cast<int>(std::ceil((end - signature.start) / barLength(signature) - kTolerance));
}

} // namespace

BarPosition barPosition(const Meter& meter, const double beat)
{
    TimeSignature current;
    int bar = 1;
    for (const auto& change : meter.changes)
    {
        if (change.start > beat + kTolerance)
        {
            break;
        }
        bar += barsUntil(current, change.start);
        current = change;
    }

    const double sinceChange = beat - current.start;
    const int fullBars = static_cast<int>(std::floor(sinceChange / barLength(current) + kTolerance));
    const double intoBar = sinceChange - fullBars * barLength(current);
    return {.bar = bar + fullBars, .beat = 1.0 + intoBar / beatLength(current)};
}

} // namespace guitarcomposer::analysis
