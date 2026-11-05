// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Transposition.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"

#include <cstdint>
#include <cstdlib>
#include <optional>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

std::int32_t pitchClassOf(const std::int32_t value)
{
    return positiveModulo(value, kSemitonesPerOctave);
}

Note spelledForKey(const Note note, const Scale& key)
{
    if (key.contains(note.pitchClass()) || std::abs(note.alteration()) >= kDoubleSharp)
    {
        return spell(note.pitchClass(), SpellingContext{.key = key});
    }
    return note;
}

Note movedRoot(const Note root, const Scale& from, const Scale& to, const KeyChange change)
{
    if (change == KeyChange::Relabel)
    {
        return spell(root.pitchClass(), SpellingContext{.key = to});
    }
    return spelledForKey(transpose(to.tonic(), intervalBetween(from.tonic(), root)), to);
}

Chord movedChord(const Chord& chord, const Scale& from, const Scale& to, const KeyChange change)
{
    const Note root = movedRoot(chord.root(), from, to, change);
    const auto shift = intervalBetween(chord.root(), root);
    const auto bass =
        chord.bass().transform([&](const Note note) { return spelledForKey(transpose(note, shift), to); });
    return {root, chord.formula(), bass};
}

std::int32_t intoMidiRange(const std::int32_t note)
{
    if (note < kLowestMidiNote)
    {
        return kLowestMidiNote + positiveModulo(note - kLowestMidiNote, kSemitonesPerOctave);
    }
    if (note > kHighestMidiNote)
    {
        return kHighestMidiNote - positiveModulo(kHighestMidiNote - note, kSemitonesPerOctave);
    }
    return note;
}

Note mappedNote(const Note note, const Scale& from, const Scale& to)
{
    if (const auto degree = from.degreeOf(note.pitchClass()))
    {
        return to.noteAt(*degree);
    }
    return transpose(note, intervalBetween(from.tonic(), to.tonic()));
}

std::int32_t mappedPitchClass(const std::int32_t pitchClass, const Scale& from, const Scale& to)
{
    return mappedNote(spell(pitchClass, SpellingContext{.key = from}), from, to).pitchClass();
}

Interval mappedInterval(const Interval interval, const Note root, const Note mappedRoot, const Scale& from,
                        const Scale& to)
{
    const auto simple = intervalBetween(mappedRoot, mappedNote(transpose(root, interval), from, to));
    return Interval(simple.number() + interval.number() - interval.simpleNumber(), simple.alteration());
}

std::optional<Chord> mappedChord(const Chord& chord, const Scale& from, const Scale& to)
{
    const Note root = mappedNote(chord.root(), from, to);
    std::vector<Interval> formula;
    formula.reserve(chord.formula().size());
    for (const auto& interval : chord.formula())
    {
        formula.push_back(mappedInterval(interval, chord.root(), root, from, to));
    }
    const auto bass = chord.bass().transform([&](const Note note) { return mappedNote(note, from, to); });
    Chord mapped(root, std::move(formula), bass);
    if (mapped.pitchClasses().size() < chord.pitchClasses().size())
    {
        return std::nullopt;
    }
    return mapped;
}

std::int32_t nearestWithPitchClass(const std::int32_t midiNote, const std::int32_t pitchClass)
{
    std::int32_t step = pitchClassOf(pitchClass - midiNote);
    if (step >= kSemitonesPerHalfOctave)
    {
        step -= kSemitonesPerOctave;
    }
    return intoMidiRange(midiNote + step);
}

} // namespace

Progression transpose(const std::span<const Chord> chords, const Scale& key, const std::int32_t semitones)
{
    const Scale movedKey(tonicSpelling(pitchClassOf(key.tonic().pitchClass() + semitones), key.type()), key.type());
    return changeKey(chords, key, movedKey, KeyChange::Transpose);
}

Progression changeKey(const std::span<const Chord> chords, const Scale& from, const Scale& to, const KeyChange change)
{
    Progression result{.key = to, .chords = {}};
    result.chords.reserve(chords.size());
    for (const auto& chord : chords)
    {
        result.chords.push_back(movedChord(chord, from, to, change));
    }
    return result;
}

std::vector<std::int32_t> transposeNotes(const std::span<const std::int32_t> midiNotes, const std::int32_t semitones)
{
    std::vector<std::int32_t> result;
    result.reserve(midiNotes.size());
    for (const std::int32_t note : midiNotes)
    {
        result.push_back(intoMidiRange(note + semitones));
    }
    return result;
}

std::expected<std::vector<std::int32_t>, MappingError> mapNotesToScale(const std::span<const std::int32_t> midiNotes,
                                                                       const Scale& from, const Scale& to)
{
    if (from.size() != to.size())
    {
        return std::unexpected(MappingError::ScaleSizesDiffer);
    }
    std::vector<std::int32_t> result;
    result.reserve(midiNotes.size());
    for (const std::int32_t note : midiNotes)
    {
        result.push_back(nearestWithPitchClass(note, mappedPitchClass(pitchClassOf(note), from, to)));
    }
    return result;
}

std::expected<Progression, MappingError> mapChordsToScale(const std::span<const Chord> chords, const Scale& from,
                                                          const Scale& to)
{
    if (from.size() != to.size())
    {
        return std::unexpected(MappingError::ScaleSizesDiffer);
    }
    Progression result{.key = to, .chords = {}};
    result.chords.reserve(chords.size());
    for (const auto& chord : chords)
    {
        auto mapped = mappedChord(chord, from, to);
        if (!mapped)
        {
            return std::unexpected(MappingError::ChordTonesMerge);
        }
        result.chords.push_back(*std::move(mapped));
    }
    return result;
}

} // namespace guitarcomposer::theory
