// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Unroll.h"

namespace guitarcomposer::sketch
{
namespace
{

void play(const Section& section, const std::size_t first, const std::size_t end, const int pass,
          UnrolledSection& unrolled)
{
    for (std::size_t index = first; index < end; ++index)
    {
        const auto& [chord, lengthBeats] = section.slots[index];
        if (chord)
        {
            unrolled.chords.push_back({.startBeats = unrolled.lengthBeats,
                                       .lengthBeats = lengthBeats,
                                       .chord = *chord,
                                       .slotIndex = index,
                                       .pass = pass});
        }
        unrolled.lengthBeats += lengthBeats;
    }
}

void playEndingOrRest(const Section& section, const int pass, const double restBeats,
                      UnrolledSection& unrolled)
{
    const auto& repeat = *section.repeat;
    for (std::size_t ending = 0; ending < repeat.endings.size(); ++ending)
    {
        if (repeat.endings[ending].passes.contains(pass))
        {
            const auto start = repeat.endingStart(ending);
            play(section, start, start + repeat.endings[ending].slotCount, pass, unrolled);
            return;
        }
    }
    if (!repeat.endings.empty() && pass < repeat.passCount)
    {
        unrolled.lengthBeats += restBeats;
    }
}

} // namespace

UnrolledSection unrollSection(const Section& section, const analysis::Meter& songMeter)
{
    UnrolledSection unrolled{.meter = sectionMeter(section, songMeter)};
    unrolled.chords.reserve(section.slots.size());
    if (!section.repeat)
    {
        play(section, 0, section.slots.size(), 1, unrolled);
        return unrolled;
    }
    const auto& repeat = *section.repeat;
    const double restBeats = oneBarAt(section, repeat.bodyEnd(), songMeter);
    play(section, 0, repeat.startSlot, 1, unrolled);
    for (int pass = 1; pass <= repeat.passCount; ++pass)
    {
        play(section, repeat.startSlot, repeat.bodyEnd(), pass, unrolled);
        playEndingOrRest(section, pass, restBeats, unrolled);
    }
    play(section, repeat.end(), section.slots.size(), 1, unrolled);
    return unrolled;
}

} // namespace guitarcomposer::sketch
