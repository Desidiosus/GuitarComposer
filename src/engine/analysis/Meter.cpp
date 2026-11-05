// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/Meter.h"

#include "engine/analysis/Beats.h"

#include <algorithm>
#include <cstdint>
#include <span>

namespace guitarcomposer::analysis
{
namespace
{

double beatLength(const TimeSignature& signature)
{
    return static_cast<double>(kQuarterNoteValue) / signature.denominator;
}

std::int32_t barsUntil(const TimeSignature& signature, const double end)
{
    // A change in the middle of a bar starts a new bar.
    return static_cast<std::int32_t>(ceilSteps(end - signature.startBeats, barLengthBeats(signature)));
}

std::span<const TimeSignature> changesUpTo(const Meter& meter, const double beat)
{
    const auto next = std::ranges::find_if(meter.changes, [beat](const TimeSignature& change)
                                           { return change.startBeats > beat + kBeatTolerance; });
    return {meter.changes.begin(), next};
}

} // namespace

BarPosition barPosition(const Meter& meter, const double beat)
{
    TimeSignature current;
    std::int32_t bar = 1;
    for (const auto& change : changesUpTo(meter, beat))
    {
        bar += barsUntil(current, change.startBeats);
        current = change;
    }

    const double sinceChange = beat - current.startBeats;
    const std::int32_t fullBars = static_cast<std::int32_t>(floorSteps(sinceChange, barLengthBeats(current)));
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
