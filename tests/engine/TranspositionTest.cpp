// SPDX-License-Identifier: GPL-3.0-or-later
// ReSharper disable CppUseStructuredBinding
#include "engine/theory/Transposition.h"

#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Note.h"
#include "engine/theory/Roman.h"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <string_view>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

constexpr int kLargestTransposition = kSemitonesPerOctave - 1;

std::vector<Chord> chordsOf(const std::initializer_list<std::string_view> symbols)
{
    std::vector<Chord> chords;
    for (const auto symbol : symbols)
    {
        chords.push_back(chordOf(symbol));
    }
    return chords;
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
    for (int semitones = -kLargestTransposition; semitones <= kLargestTransposition; ++semitones)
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
    const auto original = chordsOf(
        {"C", "Dm", "Em", "F", "G7", "Am", "Bb", "Fm", "D7", "E7/G#", "A7", "F#dim7", "C#dim7", "Bdim"});
    for (int semitones = -kLargestTransposition; semitones <= kLargestTransposition; ++semitones)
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
