// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Chord.h"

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

namespace guitarcomposer::progression
{

bool hasPlayableNotes(const Chord& chord)
{
    const auto& notes = chord.midiNotes;
    return !notes.empty() && notes.size() <= kMaxChordNotes && std::ranges::is_sorted(notes) &&
           notes.front() >= theory::kLowestMidiNote && notes.back() <= theory::kHighestMidiNote;
}

std::optional<theory::Chord> displayedName(const Chord& chord, const std::optional<theory::Scale>& scale,
                                           const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const theory::SpellingContext context{scale};
    if (chord.name && theory::agreesWithNotes(*chord.name, chord.midiNotes, catalogue))
    {
        return theory::spelledInKey(*chord.name, context);
    }
    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(chord.midiNotes), catalogue, context, options);
    return named ? std::optional(named->chord) : std::nullopt;
}

std::optional<guitar::Shape> playableShape(const Chord& chord, const guitar::Tuning& tuning, const std::int32_t capo)
{
    if (chord.shape && guitar::playsExactly(*chord.shape, chord.midiNotes, tuning, capo))
    {
        return chord.shape;
    }
    return std::nullopt;
}

std::expected<guitar::Shape, guitar::NoPlacement> displayedShape(const Chord& chord, const guitar::Profile& fretboard)
{
    if (auto saved = playableShape(chord, fretboard.tuning, fretboard.capo); saved && saved->fitsOnNeck(fretboard))
    {
        return *std::move(saved);
    }
    return guitar::placeNotes(chord.midiNotes, fretboard);
}

namespace
{

constexpr std::size_t kMinChordNotes = 2;
constexpr std::size_t kTriadNoteCount = 3;

bool isTriadOrSusChord(const theory::Chord& chord)
{
    const auto& formula = chord.formula();
    return formula.size() == kTriadNoteCount && formula.back().number() == theory::kPerfectFifth.number();
}

Chord chordWithShape(const theory::Chord& name, guitar::Shape shape, const guitar::VoicingSetup& setup)
{
    auto notes = shape.midiNotes(setup.profile.clamped());
    std::ranges::sort(notes);
    return {.midiNotes = std::move(notes), .shape = std::move(shape), .name = name};
}

std::optional<guitar::Shape> editableShape(const std::optional<Chord>& chord, const guitar::Profile& fretboard)
{
    if (!chord)
    {
        return guitar::Shape::muted(fretboard.tuning.stringCount());
    }
    auto displayed = displayedShape(*chord, fretboard);
    return displayed ? std::optional(*std::move(displayed)) : std::nullopt;
}

std::vector<std::int32_t> sortedMidiNotes(const guitar::Shape& shape, const guitar::Profile& fretboard)
{
    auto notes = shape.midiNotes(fretboard);
    std::ranges::sort(notes);
    return notes;
}

} // namespace

std::optional<Chord> editedAt(const std::optional<Chord>& chord, const FretPosition position,
                              const guitar::Profile& fretboard, const theory::Catalogue& catalogue)
{
    auto shape = editableShape(chord, fretboard);
    if (!shape)
    {
        return chord;
    }
    auto& fret = shape->frets.at(static_cast<std::size_t>(position.string));
    fret = fret == position.fret ? guitar::kMutedString : position.fret;
    if (shape->soundingCount() == 0)
    {
        return std::nullopt;
    }
    auto notes = sortedMidiNotes(*shape, fretboard);
    std::optional<theory::Chord> name;
    if (chord && chord->name && theory::agreesWithNotes(*chord->name, notes, catalogue))
    {
        name = chord->name;
    }
    return Chord{.midiNotes = std::move(notes), .shape = *std::move(shape), .name = std::move(name)};
}

Chord withShape(const theory::Chord& chord, const guitar::Shape& shape, const guitar::Profile& fretboard)
{
    auto notes = sortedMidiNotes(shape, fretboard);
    const auto bass = shape.bassPitchClass(fretboard);
    auto name = bass ? theory::withBassPitchClass(chord, *bass) : chord;
    return {.midiNotes = std::move(notes), .shape = shape, .name = std::move(name)};
}

Chord chordFromName(const theory::Chord& chord, const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup)
{
    auto [notes, shape] = guitar::voiceChord(chord, catalogue, setup);
    std::ranges::sort(notes);
    return {.midiNotes = std::move(notes), .shape = std::move(shape), .name = chord};
}

Chord chordFromPlayed(const theory::Chord& chord, const std::span<const std::int32_t> played,
                      const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup)
{
    if (played.size() >= kMinChordNotes)
    {
        auto shape = guitar::placeNotesForOneHand(played, setup)
                         .or_else([&] { return guitar::nearestCommonOrBestShape(chord, played, catalogue, setup); });
        if (shape)
        {
            return chordWithShape(chord, *std::move(shape), setup);
        }
    }
    Chord asPlayed{.midiNotes = std::ranges::to<std::vector>(played), .shape = std::nullopt, .name = chord};
    std::ranges::sort(asPlayed.midiNotes);
    return hasPlayableNotes(asPlayed) ? asPlayed : chordFromName(chord, catalogue, setup);
}

Chord guitarChordFromPlayed(const theory::Chord& chord, const std::span<const std::int32_t> played,
                            const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup)
{
    if (played.size() == kTriadNoteCount && isTriadOrSusChord(chord))
    {
        if (auto shape = guitar::nearestCommonOrBestFullShape(chord, played, catalogue, setup))
        {
            return chordWithShape(chord, *std::move(shape), setup);
        }
    }
    return chordFromPlayed(chord, played, catalogue, setup);
}

} // namespace guitarcomposer::progression
