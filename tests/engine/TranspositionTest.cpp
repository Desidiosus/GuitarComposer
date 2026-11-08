// SPDX-License-Identifier: GPL-3.0-or-later
// ReSharper disable CppUseStructuredBinding
#include "engine/theory/Transposition.h"

#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/harmony/Roman.h"
#include "engine/theory/pitch/Note.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

constexpr std::int32_t kLargestTransposition = kSemitonesPerOctave - 1;

std::vector<std::string> namesOf(const std::vector<Chord>& chords)
{
    std::vector<std::string> texts;
    for (const auto& chord : chords)
    {
        texts.push_back(nameOf(chord));
    }
    return texts;
}

} // namespace

TEST_CASE("transposing moves the key and respells chords in it", "[transposition]")
{
    const auto moved = transpose(chordsOf({"C", "Am", "F", "G7"}), key(Letter::C, kNatural, "major"), 2);
    CHECK(moved.key.tonic() == Note(Letter::D, kNatural));
    CHECK(moved.chords == chordsOf({"D", "Bm", "G", "A7"}));

    const auto flatKey = transpose(chordsOf({"C", "G7/B", "Bb"}), key(Letter::C, kNatural, "major"), 1);
    CHECK(flatKey.key.tonic() == Note(Letter::D, kFlat));
    CHECK(flatKey.chords == chordsOf({"Db", "Ab7/C", "Cb"}));

    const auto minor = transpose(chordsOf({"Am", "E7"}), key(Letter::A, kNatural, "aeolian"), -2);
    CHECK(minor.key.tonic() == Note(Letter::G, kNatural));
    CHECK(&minor.key.type() == shippedCatalogue().scale("aeolian"));
    CHECK(minor.chords == chordsOf({"Gm", "D7"}));
}

TEST_CASE("transposing up and back down restores the progression", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    const auto original = chordsOf({"C", "Em7/B", "F#dim7", "Bb", "G7sus4", "Fm/C"});
    for (std::int32_t semitones = -kLargestTransposition; semitones <= kLargestTransposition; ++semitones)
    {
        INFO(semitones << " semitones");
        const auto there = transpose(original, cMajor, semitones);
        const auto back = transpose(there.chords, there.key, -semitones);
        CHECK(back.key.tonic() == cMajor.tonic());
        CHECK(back.chords == original);
    }
}

TEST_CASE("transposing keeps every chord's roman numeral", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    const auto original =
        chordsOf({"C", "Dm", "Em", "F", "G7", "Am", "Bb", "Fm", "D7", "E7/G#", "A7", "F#dim7", "C#dim7", "Bdim"});
    for (std::int32_t semitones = -kLargestTransposition; semitones <= kLargestTransposition; ++semitones)
    {
        const auto moved = transpose(original, cMajor, semitones);
        for (std::size_t index = 0; index < original.size(); ++index)
        {
            const auto before = romanNumeral(original[index], cMajor, shippedCatalogue(), {}).text;
            const auto after = romanNumeral(moved.chords[index], moved.key, shippedCatalogue(), {}).text;
            INFO(semitones << " semitones: " << before << " became " << after);
            CHECK(after == before);
        }
    }
}

TEST_CASE("transposing avoids double accidentals by respelling in the key", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    CHECK(transpose(chordsOf({"Eb"}), cMajor, 6).chords == chordsOf({"A"}));
    CHECK(transpose(chordsOf({"G#dim7"}), cMajor, -1).chords == chordsOf({"Gdim7"}));
    CHECK(transpose(chordsOf({"E7/G#"}), cMajor, -1).chords == chordsOf({"D#7/G"}));
    CHECK(transpose(chordsOf({"Fm/Ab"}), cMajor, 1).chords == chordsOf({"Gbm/A"}));
}

TEST_CASE("a bass in the key takes the key's spelling", "[transposition]")
{
    CHECK(transpose(chordsOf({"Ab/C"}), key(Letter::C, kNatural, "major"), 1).chords == chordsOf({"A/Db"}));
    CHECK(changeKey(chordsOf({"E/G#"}), key(Letter::E, kNatural, "major"), key(Letter::A, kFlat, "major"),
                    KeyChange::Relabel)
              .chords == chordsOf({"E/Ab"}));
}

TEST_CASE("a key change either transposes or only relabels", "[transposition]")
{
    const auto eMajor = key(Letter::E, kNatural, "major");
    const auto abMajor = key(Letter::A, kFlat, "major");
    const auto chords = chordsOf({"E", "G#m", "B7", "G#m/B"});

    const auto transposed = changeKey(chords, eMajor, abMajor, KeyChange::Transpose);
    CHECK(transposed.key.tonic() == abMajor.tonic());
    CHECK(transposed.chords == chordsOf({"Ab", "Cm", "Eb7", "Cm/Eb"}));

    const auto relabelled = changeKey(chords, eMajor, abMajor, KeyChange::Relabel);
    CHECK(relabelled.chords == chordsOf({"E", "Abm", "B7", "Abm/Cb"}));
    for (std::size_t index = 0; index < chords.size(); ++index)
    {
        CHECK(relabelled.chords[index].pitchClasses() == chords[index].pitchClasses());
    }

    const auto toMinor = changeKey(chordsOf({"C", "G"}), key(Letter::C, kNatural, "major"),
                                   key(Letter::A, kNatural, "aeolian"), KeyChange::Transpose);
    CHECK(toMinor.chords == chordsOf({"A", "E"}));
}

TEST_CASE("transposed notes stay in the MIDI range", "[transposition]")
{
    CHECK(transposeNotes(std::vector{60, 64, 67}, 5) == std::vector{65, 69, 72});
    CHECK(transposeNotes(std::vector{kHighestMidiNote, 125}, 4) == std::vector{119, 117});
    CHECK(transposeNotes(std::vector{kLowestMidiNote, 2}, -3) == std::vector{9, 11});
}

TEST_CASE("mapping to another scale moves notes by degree", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    const auto cMinor = key(Letter::C, kNatural, "aeolian");
    CHECK(mapNotesToScale(std::vector{60, 62, 64, 65, 67, 69, 71, 72}, cMajor, cMinor).value() ==
          std::vector{60, 62, 63, 65, 67, 68, 70, 72});
    CHECK(mapNotesToScale(std::vector{61, 66, 70}, cMajor, cMinor).value() == std::vector{61, 66, 70});

    const auto dDorian = key(Letter::D, kNatural, "dorian");
    CHECK(mapNotesToScale(std::vector{60, 64, 61}, cMajor, dDorian).value() == std::vector{62, 65, 63});
}

TEST_CASE("mapped notes stay within half an octave of the original", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    const auto fSharpMajor = key(Letter::F, kSharp, "major");
    std::vector<std::int32_t> notes;
    for (std::int32_t note = 40; note < 90; ++note)
    {
        notes.push_back(note);
    }
    const auto mapped = mapNotesToScale(notes, cMajor, fSharpMajor).value();
    for (std::size_t index = 0; index < notes.size(); ++index)
    {
        INFO(notes[index] << " -> " << mapped[index]);
        CHECK(mapped[index] - notes[index] >= -kSemitonesPerHalfOctave);
        CHECK(mapped[index] - notes[index] < kSemitonesPerHalfOctave);
    }
}

TEST_CASE("mapping chords renames them in the target scale", "[transposition]")
{
    const auto mapped = mapChordsToScale(chordsOf({"C", "Am", "F", "G7", "G/B"}), key(Letter::C, kNatural, "major"),
                                         key(Letter::C, kNatural, "aeolian"));
    REQUIRE(mapped.has_value());
    CHECK(mapped->key.tonic() == Note(Letter::C, kNatural));
    CHECK(namesOf(mapped->chords) == std::vector<std::string>{"Cm", "Ab", "Fm", "Gm7", "Gm/Bb"});
}

TEST_CASE("mapping chords keeps their roots and extensions", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    const auto cMinor = key(Letter::C, kNatural, "aeolian");
    const auto mapped = mapChordsToScale(chordsOf({"C6", "C9"}), cMajor, cMinor);
    REQUIRE(mapped.has_value());
    CHECK(mapped->chords ==
          std::vector{Chord(Note(Letter::C, kNatural), {kMinorThird, kPerfectFifth, kMinorSixth}), chordOf("Cm9")});
}

TEST_CASE("mapping refuses to merge two notes of a chord", "[transposition]")
{
    CHECK(mapChordsToScale(chordsOf({"C7#9"}), key(Letter::C, kNatural, "major"), key(Letter::C, kNatural, "aeolian"))
              .error() == MappingError::ChordTonesMerge);
}

TEST_CASE("mapping needs scales of the same size", "[transposition]")
{
    const auto cMajor = key(Letter::C, kNatural, "major");
    const auto pentatonic = key(Letter::C, kNatural, "major-pentatonic");
    CHECK(mapNotesToScale(std::vector{60}, cMajor, pentatonic).error() == MappingError::ScaleSizesDiffer);
    CHECK(mapChordsToScale(chordsOf({"C"}), cMajor, pentatonic).error() == MappingError::ScaleSizesDiffer);
}
