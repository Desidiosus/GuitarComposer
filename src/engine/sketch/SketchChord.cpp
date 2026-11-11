// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/SketchChord.h"

#include "engine/guitar/Voicing.h"
#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/chords/Naming.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::sketch
{

bool hasPlayableNotes(const SketchChord& chord)
{
    const auto& notes = chord.midiNotes;
    return !notes.empty() && notes.size() <= kMaxChordNotes && std::ranges::is_sorted(notes) &&
           notes.front() >= theory::kLowestMidiNote && notes.back() <= theory::kHighestMidiNote;
}

std::optional<theory::Chord> shownChord(const SketchChord& chord, const std::optional<theory::Scale>& scale,
                                        const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const theory::SpellingContext context{scale};
    if (chord.name && theory::agreesWithNotes(*chord.name, chord.midiNotes, catalogue))
    {
        return theory::respell(*chord.name, context, options.spelling);
    }
    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(chord.midiNotes), catalogue, context, options);
    return named ? std::optional(named->chord) : std::nullopt;
}

std::optional<guitar::Shape> playableShape(const SketchChord& chord, const guitar::Tuning& tuning,
                                           const std::int32_t capo)
{
    if (chord.shape && guitar::playsExactly(*chord.shape, chord.midiNotes, tuning, capo))
    {
        return chord.shape;
    }
    return std::nullopt;
}

SketchChord chordFromName(const theory::Chord& chord, const theory::Catalogue& catalogue, const guitar::Setup& setup)
{
    auto [notes, shape] = guitar::voiceChord(chord, catalogue, setup);
    std::ranges::sort(notes);
    return {.midiNotes = std::move(notes), .shape = std::move(shape), .name = chord};
}

} // namespace guitarcomposer::sketch
