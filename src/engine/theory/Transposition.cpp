// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Transposition.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"

#include <cstdlib>

namespace guitarcomposer::theory
{
namespace
{

int pitchClassOf(const int value)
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

int intoMidiRange(const int note)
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

} // namespace

Progression transpose(const std::span<const Chord> chords, const Scale& key, const int semitones)
{
    const Scale movedKey(tonicSpelling(pitchClassOf(key.tonic().pitchClass() + semitones), key.type()),
                         key.type());
    return changeKey(chords, key, movedKey, KeyChange::Transpose);
}

Progression changeKey(const std::span<const Chord> chords, const Scale& from, const Scale& to,
                      const KeyChange change)
{
    Progression result{.key = to, .chords = {}};
    result.chords.reserve(chords.size());
    for (const auto& chord : chords)
    {
        result.chords.push_back(movedChord(chord, from, to, change));
    }
    return result;
}

std::vector<int> transposeNotes(const std::span<const int> midiNotes, const int semitones)
{
    std::vector<int> result;
    result.reserve(midiNotes.size());
    for (const int note : midiNotes)
    {
        result.push_back(intoMidiRange(note + semitones));
    }
    return result;
}

} // namespace guitarcomposer::theory
