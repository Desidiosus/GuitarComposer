// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "engine/session/SessionChord.h"
#include "engine/theory/time/Meter.h"

#include <span>
#include <vector>

namespace guitarcomposer::session
{

struct ImportedChord
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    SessionChord chord;
};

/// \p chords are in start order. Silence becomes a rest only over whole empty bars of \p meter.
/// Shorter silence extends the chord before it.
std::vector<ChordSlot> slotsFrom(std::span<const ImportedChord> chords, double gridStepBeats,
                                 const theory::Meter& meter);

} // namespace guitarcomposer::session
