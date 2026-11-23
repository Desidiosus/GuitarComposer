// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/SketchChord.h"

#include "engine/guitar/Voicing.h"
#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/chords/Naming.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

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

std::expected<guitar::Shape, guitar::NoPlacement> shownShape(const SketchChord& chord, const guitar::Profile& board)
{
    if (auto grip = playableShape(chord, board.tuning, board.capo); grip && grip->fitsOnNeck(board))
    {
        return *std::move(grip);
    }
    return guitar::placeNotes(chord.midiNotes, board);
}

namespace
{

constexpr std::size_t kMinChordNotes = 2;

std::optional<guitar::Shape> editableShape(const std::optional<SketchChord>& chord, const guitar::Profile& board)
{
    if (!chord)
    {
        return guitar::Shape::muted(board.tuning.stringCount());
    }
    auto shown = shownShape(*chord, board);
    return shown ? std::optional(*std::move(shown)) : std::nullopt;
}

} // namespace

std::optional<SketchChord> editedAt(const std::optional<SketchChord>& chord, const FretSpot spot,
                                    const guitar::Profile& board, const theory::Catalogue& catalogue)
{
    auto shape = editableShape(chord, board);
    if (!shape)
    {
        return chord;
    }
    auto& fret = shape->frets.at(static_cast<std::size_t>(spot.string));
    fret = fret == spot.fret ? guitar::kMutedString : spot.fret;
    if (shape->soundingCount() == 0)
    {
        return std::nullopt;
    }
    auto notes = shape->midiNotes(board.tuning, board.capo);
    std::ranges::sort(notes);
    std::optional<theory::Chord> name;
    if (chord && chord->name && theory::agreesWithNotes(*chord->name, notes, catalogue))
    {
        name = chord->name;
    }
    return SketchChord{.midiNotes = std::move(notes), .shape = *std::move(shape), .name = std::move(name)};
}

SketchChord chordFromName(const theory::Chord& chord, const theory::Catalogue& catalogue, const guitar::Setup& setup)
{
    auto [notes, shape] = guitar::voiceChord(chord, catalogue, setup);
    std::ranges::sort(notes);
    return {.midiNotes = std::move(notes), .shape = std::move(shape), .name = chord};
}

SketchChord chordFromPlayed(const theory::Chord& chord, const std::span<const std::int32_t> played,
                            const theory::Catalogue& catalogue, const guitar::Setup& setup)
{
    auto voiced =
        played.size() < kMinChordNotes ? std::nullopt : guitar::closestVoicing(chord, played, catalogue, setup);
    if (voiced)
    {
        std::ranges::sort(voiced->notes);
        return {.midiNotes = std::move(voiced->notes), .shape = std::move(voiced->shape), .name = chord};
    }
    SketchChord asPlayed{.midiNotes = std::ranges::to<std::vector>(played), .shape = std::nullopt, .name = chord};
    std::ranges::sort(asPlayed.midiNotes);
    return hasPlayableNotes(asPlayed) ? asPlayed : chordFromName(chord, catalogue, setup);
}

} // namespace guitarcomposer::sketch
