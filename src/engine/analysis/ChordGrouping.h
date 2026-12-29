// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/DetectionMode.h"
#include "engine/analysis/NoteEvent.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/scales/ScaleFinder.h"
#include "engine/theory/time/Meter.h"

#include <cstdint>
#include <span>
#include <vector>

namespace guitarcomposer::analysis
{

struct NoteGroup
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    std::vector<std::int32_t> notes;
};

struct DetectedChord
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    theory::ChordName name;
    /// In ascending order
    std::vector<std::int32_t> notes;
};

struct Detection
{
    std::vector<DetectedChord> chords;
    std::vector<theory::ScaleMatch> scales;
};

std::vector<NoteGroup> groupNotesForComplexDetection(std::span<const NoteEvent> events, const theory::Meter& meter);

Detection detectChords(std::span<const NoteEvent> events, const theory::Meter& meter, DetectionMode mode,
                       const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

} // namespace guitarcomposer::analysis
