// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Section.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <functional>
#include <ranges>
#include <utility>

namespace guitarcomposer::sketch
{
namespace
{

double oneBarAt(const Section& section, const std::size_t index, const analysis::Meter& songMeter)
{
    const auto meter = sectionMeter(section, songMeter);
    return analysis::barLengthBeats(analysis::signatureAt(meter, section.startBeatsOf(index)));
}

void insertSlot(Section& section, const std::size_t index, ChordSlot slot)
{
    if (index > section.slots.size())
    {
        return;
    }
    section.slots.insert(section.slots.begin() + static_cast<std::ptrdiff_t>(index), std::move(slot));
}

} // namespace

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

} // namespace guitarcomposer::sketch
