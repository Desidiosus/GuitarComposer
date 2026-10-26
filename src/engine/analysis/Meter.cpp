// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/Meter.h"

#include <algorithm>
#include <cmath>
#include <span>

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

int barsUntil(const TimeSignature& signature, const double end)
{
    // A change in the middle of a bar starts a new bar.
    return static_cast<int>(std::ceil((end - signature.startBeats) / barLengthBeats(signature) - kTolerance));
}

std::span<const TimeSignature> changesUpTo(const Meter& meter, const double beat)
{
    const auto next = std::ranges::find_if(meter.changes, [beat](const TimeSignature& change)
                                           { return change.startBeats > beat + kTolerance; });
    return {meter.changes.begin(), next};
}

} // namespace

BarPosition barPosition(const Meter& meter, const double beat)
{
    TimeSignature current;
    int bar = 1;
    for (const auto& change : changesUpTo(meter, beat))
    {
        bar += barsUntil(current, change.startBeats);
        current = change;
    }

    const double sinceChange = beat - current.startBeats;
    const int fullBars = static_cast<int>(std::floor(sinceChange / barLengthBeats(current) + kTolerance));
    const double intoBar = sinceChange - fullBars * barLengthBeats(current);
    return {.bar = bar + fullBars, .beatInBar = 1.0 + intoBar / beatLength(current)};
}

TimeSignature signatureAt(const Meter& meter, const double beat)
{
    const auto changes = changesUpTo(meter, beat);
    return changes.empty() ? TimeSignature{} : changes.back();
}

double barLengthBeats(const TimeSignature& signature)
{
    return beatLength(signature) * signature.numerator;
}

} // namespace guitarcomposer::analysis
