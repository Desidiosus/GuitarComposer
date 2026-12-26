// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/progression/Chord.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordText.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

/// A chord or a single note of the recording
struct RecordedChord
{
    double startBeats = 0.0;
    progression::Chord chord;
    SlotText text;
};

bool isSingleNote(const RecordedChord& chord);

progression::Chord chordToPlay(const RecordedChord& recordedChord, bool playAsGuitarChords,
                               const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup);
progression::Chord chordForSection(const RecordedChord& recordedChord, bool playAsGuitarChords,
                                   const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup);

std::vector<RecordedChord> recordedChords(std::span<const analysis::NoteEvent> notes, const theory::Meter& songMeter,
                                          const std::optional<theory::Scale>& scale, const theory::Catalogue& catalogue,
                                          const theory::DisplayOptions& options);

/// A chord that gains notes while recording is still the same chord.
/// Every index in \p indices must be valid in both lists.
bool areSameChords(std::span<const RecordedChord> before, std::span<const RecordedChord> after,
                   std::span<const std::size_t> indices);

/// Cuts the notes that sound during the chords at \p indices and leaves silence there.
/// \p chords must hold every chord detected in \p notes, in order.
std::vector<analysis::NoteEvent> withoutChords(std::span<const analysis::NoteEvent> notes,
                                               std::span<const RecordedChord> chords,
                                               std::span<const std::size_t> indices);

} // namespace guitarcomposer::plugin
