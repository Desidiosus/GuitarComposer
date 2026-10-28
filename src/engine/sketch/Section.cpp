// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Section.h"

#include "engine/analysis/Beats.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::sketch
{
namespace
{

void insertSlot(Section& section, const std::size_t index, ChordSlot slot)
{
    if (index > section.slots.size())
    {
        return;
    }
    section.slots.insert(section.slots.begin() + static_cast<std::ptrdiff_t>(index), std::move(slot));
}

double firstGridLineFrom(const double beat, const double gridStep)
{
    return analysis::ceilSteps(beat, gridStep) * gridStep;
}

double nearestGridLine(const double beat, const double gridStep)
{
    return analysis::roundSteps(beat, gridStep) * gridStep;
}

} // namespace

std::size_t Repeat::bodyEnd() const
{
    return startSlot + bodySlotCount;
}

std::size_t Repeat::endingStart(const std::size_t ending) const
{
    return std::ranges::fold_left(endings | std::views::take(ending) |
                                      std::views::transform(&Ending::slotCount),
                                  bodyEnd(), std::plus{});
}

std::size_t Repeat::endingEnd(const std::size_t ending) const
{
    return endingStart(ending + 1);
}

std::size_t Repeat::end() const
{
    return endingStart(endings.size());
}

std::optional<std::size_t> Repeat::endingHolding(const int pass) const
{
    const auto found =
        std::ranges::find_if(endings, [pass](const Ending& ending) { return ending.passes.contains(pass); });
    if (found == endings.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - endings.begin());
}

double Section::lengthBeats() const
{
    return startBeatsOf(slots.size());
}

double Section::startBeatsOf(const std::size_t index) const
{
    return std::ranges::fold_left(
        slots | std::views::take(index) | std::views::transform(&ChordSlot::lengthBeats), 0.0, std::plus{});
}

analysis::Meter sectionMeter(const Section& section, const analysis::Meter& songMeter)
{
    return section.meter.value_or(songMeter);
}

double oneBarAt(const Section& section, const std::size_t index, const analysis::Meter& songMeter)
{
    const auto meter = sectionMeter(section, songMeter);
    return analysis::barLengthBeats(analysis::signatureAt(meter, section.startBeatsOf(index)));
}

void insertChord(Section& section, const std::size_t index, SketchChord chord,
                 const analysis::Meter& songMeter)
{
    insertSlot(section, index,
               {.chord = std::move(chord), .lengthBeats = oneBarAt(section, index, songMeter)});
}

void insertNoChord(Section& section, const std::size_t index, const analysis::Meter& songMeter)
{
    insertSlot(section, index, {.chord = std::nullopt, .lengthBeats = oneBarAt(section, index, songMeter)});
}

void deleteSlot(Section& section, const std::size_t index)
{
    if (index >= section.slots.size())
    {
        return;
    }
    section.slots.erase(section.slots.begin() + static_cast<std::ptrdiff_t>(index));
}

void moveSlot(Section& section, const std::size_t from, const std::size_t to)
{
    if (from >= section.slots.size() || to >= section.slots.size())
    {
        return;
    }
    ChordSlot moved = std::move(section.slots[from]);
    deleteSlot(section, from);
    insertSlot(section, to, std::move(moved));
}

void resizeSlot(Section& section, const std::size_t index, const double lengthBeats,
                const double gridStepBeats)
{
    if (index >= section.slots.size())
    {
        return;
    }
    if (!std::isfinite(lengthBeats) || !std::isfinite(gridStepBeats) || gridStepBeats <= 0.0)
    {
        return;
    }
    const double startBeats = section.startBeatsOf(index);
    const double endBeats = std::max(nearestGridLine(startBeats + lengthBeats, gridStepBeats),
                                     firstGridLineFrom(startBeats + gridStepBeats, gridStepBeats));
    section.slots[index].lengthBeats = endBeats - startBeats;
}

} // namespace guitarcomposer::sketch
