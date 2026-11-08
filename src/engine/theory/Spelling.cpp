// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Spelling.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <optional>
#include <tuple>
#include <vector>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::array kSharpNames{Note(Letter::C, kNatural), Note(Letter::C, kSharp),   Note(Letter::D, kNatural),
                                 Note(Letter::D, kSharp),   Note(Letter::E, kNatural), Note(Letter::F, kNatural),
                                 Note(Letter::F, kSharp),   Note(Letter::G, kNatural), Note(Letter::G, kSharp),
                                 Note(Letter::A, kNatural), Note(Letter::A, kSharp),   Note(Letter::B, kNatural)};

constexpr std::array kFlatNames{Note(Letter::C, kNatural), Note(Letter::D, kFlat),    Note(Letter::D, kNatural),
                                Note(Letter::E, kFlat),    Note(Letter::E, kNatural), Note(Letter::F, kNatural),
                                Note(Letter::G, kFlat),    Note(Letter::G, kNatural), Note(Letter::A, kFlat),
                                Note(Letter::A, kNatural), Note(Letter::B, kFlat),    Note(Letter::B, kNatural)};

constexpr std::array kMixedNames{Note(Letter::C, kNatural), Note(Letter::C, kSharp),   Note(Letter::D, kNatural),
                                 Note(Letter::E, kFlat),    Note(Letter::E, kNatural), Note(Letter::F, kNatural),
                                 Note(Letter::F, kSharp),   Note(Letter::G, kNatural), Note(Letter::A, kFlat),
                                 Note(Letter::A, kNatural), Note(Letter::B, kFlat),    Note(Letter::B, kNatural)};

std::size_t index(const std::int32_t pitchClass)
{
    return static_cast<std::size_t>(positiveModulo(pitchClass, kSemitonesPerOctave));
}

std::int32_t alterationReaching(const std::int32_t pitchClass, const Letter letter)
{
    const std::int32_t alteration = positiveModulo(pitchClass - naturalPitchClass(letter), kSemitonesPerOctave);
    return alteration > kSemitonesPerHalfOctave ? alteration - kSemitonesPerOctave : alteration;
}

std::tuple<std::int32_t, std::int32_t, std::int32_t> tonicScore(const Note tonic, const ScaleType& type)
{
    std::int32_t doubles = 0;
    std::int32_t total = 0;
    for (const auto& interval : type.formula)
    {
        const std::int32_t noteAlteration = std::abs(transpose(tonic, interval).alteration());
        doubles += noteAlteration >= kDoubleSharp ? 1 : 0;
        total += noteAlteration;
    }
    return {doubles, total, tonic.alteration() > 0 ? 1 : 0};
}

Note spellOutsideScale(const std::int32_t pitchClass, const Scale& key)
{
    const auto tonic = key.tonic();
    const auto interval = intervalForSemitones(pitchClass - tonic.pitchClass());
    const auto preferred = transpose(tonic, interval);
    const auto alternative = transpose(tonic, enharmonic(interval, interval.alteration()));
    return std::abs(alternative.alteration()) < std::abs(preferred.alteration()) ? alternative : preferred;
}

} // namespace

Note tonicSpelling(const std::int32_t pitchClass, const ScaleType& type)
{
    std::optional<Note> best;
    std::tuple<std::int32_t, std::int32_t, std::int32_t> bestScore{};

    for (std::int32_t index = 0; index < kLettersPerOctave; ++index)
    {
        const auto letter = letterFromIndex(index);
        const std::int32_t alteration = alterationReaching(pitchClass, letter);
        if (std::abs(alteration) > kSharp)
        {
            continue;
        }

        const Note tonic(letter, alteration);
        if (const auto score = tonicScore(tonic, type); !best || score < bestScore)
        {
            best = tonic;
            bestScore = score;
        }
    }
    return *best;
}

Note spell(const std::int32_t pitchClass, const SpellingContext& context, const SpellingPolicy policy)
{
    switch (policy)
    {
    case SpellingPolicy::Sharps:
        return kSharpNames[index(pitchClass)];
    case SpellingPolicy::Flats:
        return kFlatNames[index(pitchClass)];
    case SpellingPolicy::ScaleAware:
        break;
    }

    if (!context.key)
    {
        return kMixedNames[index(pitchClass)];
    }
    if (const auto inScale = context.key->noteOf(pitchClass))
    {
        return *inScale;
    }
    return spellOutsideScale(pitchClass, *context.key);
}

Note withoutDoubleAccidental(const Note note, const SpellingContext& context, const SpellingPolicy policy)
{
    if (std::abs(note.alteration()) >= kDoubleSharp)
    {
        return spell(note.pitchClass(), context, policy);
    }
    return note;
}

Note spellBass(const Chord& chord, const std::int32_t bassPitchClass, const SpellingContext& context,
               const SpellingPolicy policy)
{
    const auto notes = chord.notes();
    const auto chordTone = std::ranges::find(notes, bassPitchClass, &Note::pitchClass);
    if (chordTone == notes.end())
    {
        return spell(bassPitchClass, context, policy);
    }
    return withoutDoubleAccidental(*chordTone, context, policy);
}

Chord spelledChord(const Chord& chord, const SpellingContext& context, const SpellingPolicy policy)
{
    const Note root = spell(chord.root().pitchClass(), context, policy);
    const auto bass = chord.bass();
    return {root, chord.formula(),
            bass ? std::optional(spellBass(Chord(root, chord.formula()), bass->pitchClass(), context, policy))
                 : std::nullopt};
}

Chord respell(const Chord& chord, const SpellingContext& context, const SpellingPolicy policy)
{
    if (policy == SpellingPolicy::ScaleAware && !context.key)
    {
        return chord;
    }
    return spelledChord(chord, context, policy);
}

} // namespace guitarcomposer::theory
