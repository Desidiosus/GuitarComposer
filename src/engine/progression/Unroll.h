// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/math/FloatCompare.h"
#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace guitarcomposer::progression
{

struct UnrolledChord
{
    /// From the section's start
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    Chord chord;
    std::size_t slotIndex = 0;
    /// Counted from 1.
    std::int32_t pass = 1;

    bool operator==(const UnrolledChord& other) const
    {
        return math::almostEqual(startBeats, other.startBeats) && math::almostEqual(lengthBeats, other.lengthBeats) &&
               chord == other.chord && slotIndex == other.slotIndex && pass == other.pass;
    }
};

struct UnrolledSection
{
    std::vector<UnrolledChord> chords{};
    double lengthBeats = 0.0;
    theory::Meter meter{};

    bool operator==(const UnrolledSection& other) const
    {
        return chords == other.chords && math::almostEqual(lengthBeats, other.lengthBeats) && meter == other.meter;
    }
};

/// \p songMeter counts from the section's start.
UnrolledSection unrollSection(const session::Section& section, const theory::Meter& songMeter);
/// Maps a beat of unrollSection() back to the written section. A pass that plays the rest bar maps to the end of
/// the repeat.
double writtenBeatAt(const session::Section& section, const theory::Meter& songMeter, double playedBeats);

} // namespace guitarcomposer::progression
