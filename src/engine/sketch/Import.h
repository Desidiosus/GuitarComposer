// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "engine/sketch/SketchChord.h"

#include <span>
#include <vector>

namespace guitarcomposer::sketch
{

struct TimedSketchChord
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    SketchChord chord;
};

/// \p chords are in start order. Silence becomes a rest only over whole empty bars of \p meter.
/// Shorter silence extends the chord before it.
std::vector<ChordSlot> slotsFrom(std::span<const TimedSketchChord> chords, double gridStepBeats,
                                 const analysis::Meter& meter);

} // namespace guitarcomposer::sketch
