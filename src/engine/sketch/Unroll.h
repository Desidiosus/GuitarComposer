// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/math/FloatCompare.h"
#include "engine/sketch/Section.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace guitarcomposer::sketch
{

struct TimedChord
{
    /// From the section's start
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    SketchChord chord;
    std::size_t slotIndex = 0;
    /// Counted from 1.
    std::int32_t pass = 1;

    bool operator==(const TimedChord& other) const
    {
        return math::almostEqual(startBeats, other.startBeats) && math::almostEqual(lengthBeats, other.lengthBeats) &&
               chord == other.chord && slotIndex == other.slotIndex && pass == other.pass;
    }
};

struct UnrolledSection
{
    std::vector<TimedChord> chords{};
    double lengthBeats = 0.0;
    analysis::Meter meter{};

    bool operator==(const UnrolledSection& other) const
    {
        return chords == other.chords && math::almostEqual(lengthBeats, other.lengthBeats) && meter == other.meter;
    }
};

/// \p songMeter counts from the section's start.
UnrolledSection unrollSection(const Section& section, const analysis::Meter& songMeter);
/// Maps a beat of unrollSection() back to the written section. A pass that plays the rest bar maps to the end of
/// the repeat.
double writtenBeatAt(const Section& section, const analysis::Meter& songMeter, double playedBeats);

} // namespace guitarcomposer::sketch
