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

double barLengthBeats(const TimeSignature& signature)
{
    return beatLength(signature) * signature.numerator;
}

int barsUntil(const TimeSignature& signature, const double end)
{
    // A change in the middle of a bar starts a new bar.
    return static_cast<int>(std::ceil((end - signature.startBeats) / barLengthBeats(signature) - kTolerance));
}

} // namespace

BarPosition barPosition(const Meter& meter, const double beat)
{
    TimeSignature current;
    int bar = 1;
    for (const auto& change : meter.changes)
    {
        if (change.startBeats > beat + kTolerance)
        {
            break;
        }
        bar += barsUntil(current, change.startBeats);
        current = change;
    }

    const double sinceChange = beat - current.startBeats;
    const int fullBars = static_cast<int>(std::floor(sinceChange / barLengthBeats(current) + kTolerance));
    const double intoBar = sinceChange - fullBars * barLengthBeats(current);
    return {.bar = bar + fullBars, .beatInBar = 1.0 + intoBar / beatLength(current)};
}

} // namespace guitarcomposer::analysis
