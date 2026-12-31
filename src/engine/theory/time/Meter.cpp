// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/time/Meter.h"

#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <functional>
#include <span>

namespace guitarcomposer::theory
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
    return static_cast<std::int32_t>(ceilSteps(end - signature.startBeats, barLengthInBeats(signature)));
}

std::span<const TimeSignature> changesUpTo(const Meter& meter, const double beat)
{
    const auto next = std::ranges::find_if(meter.changes, [beat](const TimeSignature& change)
                                           { return change.startBeats > beat + kBeatTolerance; });
    return {meter.changes.begin(), next};
}

} // namespace

bool isValid(const TimeSignature& signature)
{
    return std::isfinite(signature.startBeats) && signature.startBeats >= 0.0 && signature.numerator > 0 &&
           signature.numerator <= kMaxNumerator && signature.denominator > 0 &&
           signature.denominator <= kMaxDenominator &&
           std::has_single_bit(static_cast<std::uint32_t>(signature.denominator));
}

bool isValid(const Meter& meter)
{
    return std::ranges::all_of(meter.changes, [](const TimeSignature& signature) { return isValid(signature); }) &&
           std::ranges::adjacent_find(meter.changes, std::greater_equal{}, &TimeSignature::startBeats) ==
               meter.changes.end();
}

BarStart barStartAt(const Meter& meter, const double beat)
{
    TimeSignature current;
    std::int32_t bar = 1;
    for (const auto& change : changesUpTo(meter, beat))
    {
        bar += barsUntil(current, change.startBeats);
        current = change;
    }

    const double length = barLengthInBeats(current);
    const auto fullBars = static_cast<std::int32_t>(floorSteps(beat - current.startBeats, length));
    return {.bar = bar + fullBars, .beats = current.startBeats + fullBars * length};
}

double barStartBeats(const Meter& meter, const std::int32_t barNumber)
{
    TimeSignature current;
    std::int32_t currentBar = 1;
    for (const auto& change : meter.changes)
    {
        const std::int32_t barsBeforeChange = barsUntil(current, change.startBeats);
        if (barNumber < currentBar + barsBeforeChange)
        {
            break;
        }
        currentBar += barsBeforeChange;
        current = change;
    }
    return current.startBeats + static_cast<double>(barNumber - currentBar) * barLengthInBeats(current);
}

bool isOnBarLine(const Meter& meter, const double beat)
{
    return beat - barStartAt(meter, beat).beats < kBeatTolerance;
}

bool spansWholeBar(const Meter& meter, const double from, const double to)
{
    return from + barLengthInBeatsAt(meter, from) < to + kBeatTolerance;
}

double nextBarLine(const Meter& meter, const double beat)
{
    const auto bar = barStartAt(meter, beat);
    if (beat - bar.beats < kBeatTolerance)
    {
        return bar.beats;
    }
    return bar.beats + barLengthInBeatsAt(meter, bar.beats);
}

BarPosition barPosition(const Meter& meter, const double beat)
{
    const auto start = barStartAt(meter, beat);
    return {.bar = start.bar, .beatInBar = 1.0 + (beat - start.beats) / beatLength(signatureAt(meter, beat))};
}

TimeSignature signatureAt(const Meter& meter, const double beat)
{
    const auto changes = changesUpTo(meter, beat);
    return changes.empty() ? TimeSignature{} : changes.back();
}

void changeSignature(Meter& meter, const TimeSignature& signature)
{
    std::erase_if(meter.changes,
                  [&signature](const TimeSignature& change) { return change.startBeats >= signature.startBeats; });
    meter.changes.push_back(signature);
}

double barLengthInBeats(const TimeSignature& signature)
{
    return beatLength(signature) * signature.numerator;
}

double barLengthInBeatsAt(const Meter& meter, const double beat)
{
    return barLengthInBeats(signatureAt(meter, beat));
}

} // namespace guitarcomposer::theory
