// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Import.h"

#include "engine/analysis/Beats.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::sketch
{
namespace
{

double endOf(const std::span<const TimedSketchChord> chords, const std::size_t index, const double gridStepBeats)
{
    const auto& chord = chords[index];
    const double ownEnd = analysis::nearestGridLine(chord.startBeats + chord.lengthBeats, gridStepBeats);
    if (index + 1 == chords.size())
    {
        return ownEnd;
    }
    return std::min(ownEnd, analysis::nearestGridLine(chords[index + 1].startBeats, gridStepBeats));
}

struct TimedSlot
{
    std::optional<SketchChord> chord;
    double start = 0.0;
    double end = 0.0;
};

bool sameChord(const SketchChord& first, const SketchChord& second)
{
    return first.name ? first.name == second.name : first.midiNotes == second.midiNotes;
}

bool continuesLastChord(const std::vector<TimedSlot>& slots, const SketchChord& chord)
{
    return !slots.empty() && slots.back().chord && sameChord(*slots.back().chord, chord);
}

double nextBarLine(const analysis::Meter& meter, const double beat)
{
    const auto bar = analysis::barStartAt(meter, beat);
    if (beat - bar.beats < analysis::kBeatTolerance)
    {
        return bar.beats;
    }
    return bar.beats + analysis::barLengthBeats(analysis::signatureAt(meter, bar.beats));
}

bool holdsWholeBar(const analysis::Meter& meter, const double from, const double to)
{
    return from + analysis::barLengthBeats(analysis::signatureAt(meter, from)) < to + analysis::kBeatTolerance;
}

void fillGap(std::vector<TimedSlot>& slots, const double start, const analysis::Meter& meter)
{
    if (slots.empty())
    {
        if (start > analysis::kBeatTolerance)
        {
            slots.push_back({.chord = std::nullopt, .start = 0.0, .end = start});
        }
        return;
    }
    auto& previous = slots.back();
    if (start - previous.end < analysis::kBeatTolerance)
    {
        return;
    }
    const double restStart = nextBarLine(meter, previous.end);
    if (!holdsWholeBar(meter, restStart, start))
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

std::vector<ChordSlot> slotsFrom(const std::span<const TimedSketchChord> chords, const double gridStepBeats,
                                 const analysis::Meter& meter)
{
    std::vector<TimedSlot> timed;
    for (std::size_t index = 0; index < chords.size(); ++index)
    {
        const auto& chord = chords[index].chord;
        const double start = analysis::nearestGridLine(chords[index].startBeats, gridStepBeats);
        const double end = endOf(chords, index, gridStepBeats);
        if (end - start < analysis::kBeatTolerance)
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

} // namespace guitarcomposer::sketch
