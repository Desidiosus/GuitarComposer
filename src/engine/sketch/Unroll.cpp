// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Unroll.h"

namespace guitarcomposer::sketch
{

UnrolledSection unrollSection(const Section& section, const analysis::Meter& songMeter)
{
    UnrolledSection unrolled{.meter = sectionMeter(section, songMeter)};
    unrolled.chords.reserve(section.slots.size());
    for (const auto& [chord, lengthBeats] : section.slots)
    {
        if (chord)
        {
            unrolled.chords.push_back(
                {.startBeats = unrolled.lengthBeats, .lengthBeats = lengthBeats, .chord = *chord});
        }
        unrolled.lengthBeats += lengthBeats;
    }
    return unrolled;
}

} // namespace guitarcomposer::sketch
