// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Import.h"

#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::session
{
namespace
{

double endOf(const std::span<const ImportedChord> chords, const std::size_t index, const double gridStepBeats)
{
    const auto& chord = chords[index];
    const double ownEnd = theory::nearestGridLine(chord.startBeats + chord.lengthBeats, gridStepBeats);
    if (index + 1 == chords.size())
    {
        return ownEnd;
    }
    return std::min(ownEnd, theory::nearestGridLine(chords[index + 1].startBeats, gridStepBeats));
}

struct TimedSlot
{
    std::optional<SessionChord> chord;
    double start = 0.0;
    double end = 0.0;
};

bool sameChord(const SessionChord& first, const SessionChord& second)
{
    return first.name ? first.name == second.name : first.midiNotes == second.midiNotes;
}

bool continuesLastChord(const std::vector<TimedSlot>& slots, const SessionChord& chord)
{
    return !slots.empty() && slots.back().chord && sameChord(*slots.back().chord, chord);
}

bool spansWholeBar(const theory::Meter& meter, const double from, const double to)
{
    return from + theory::barLengthBeats(theory::signatureAt(meter, from)) < to + theory::kBeatTolerance;
}

void fillGap(std::vector<TimedSlot>& slots, const double start, const theory::Meter& meter)
{
    if (slots.empty())
    {
        if (start > theory::kBeatTolerance)
        {
            slots.push_back({.chord = std::nullopt, .start = 0.0, .end = start});
        }
        return;
    }
    auto& previous = slots.back();
    if (start - previous.end < theory::kBeatTolerance)
    {
        return;
    }
    const double restStart = theory::nextBarLine(meter, previous.end);
    if (!spansWholeBar(meter, restStart, start))
    {
        previous.end = start;
        return;
    }
    previous.end = restStart;
    slots.push_back({.chord = std::nullopt, .start = restStart, .end = start});
}

ChordSlot cappedSlot(TimedSlot timed)
{
    return {.chord = std::move(timed.chord), .lengthBeats = std::min(timed.end - timed.start, kMaxSlotBeats)};
}

} // namespace

std::vector<ChordSlot> slotsFrom(const std::span<const ImportedChord> chords, const double gridStepBeats,
                                 const theory::Meter& meter)
{
    std::vector<TimedSlot> timed;
    for (std::size_t index = 0; index < chords.size(); ++index)
    {
        const auto& chord = chords[index].chord;
        const double start = theory::nearestGridLine(chords[index].startBeats, gridStepBeats);
        const double end = endOf(chords, index, gridStepBeats);
        if (end - start < theory::kBeatTolerance)
        {
            continue;
        }
        fillGap(timed, start, meter);
        if (continuesLastChord(timed, chord))
        {
            timed.back().end = end;
            continue;
        }
        timed.push_back({.chord = chord, .start = start, .end = end});
    }
    return timed | std::views::transform(cappedSlot) | std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::session
