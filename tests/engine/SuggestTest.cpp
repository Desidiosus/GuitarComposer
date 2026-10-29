// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Suggest.h"

#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Diatonic.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <string_view>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

constexpr int kSubdominant = 4;

std::vector<Suggestion> suggest(const std::string_view seed, const Scale& scale, const SuggestionPool pool)
{
    return suggestNextChords(chordOf(seed), scale, pool, shippedCatalogue());
}

std::vector<Chord> suggestedChords(const std::vector<Suggestion>& suggestions)
{
    std::vector<Chord> chords;
    for (const auto& suggestion : suggestions)
    {
        chords.push_back(suggestion.chord);
    }
    return chords;
}

std::vector<Chord> inCMajor(const std::string_view seed)
{
    return suggestedChords(suggest(seed, key(Letter::C, kNatural, "major"), SuggestionPool::InScale));
}

bool containsChord(const std::vector<Chord>& chords, const std::string_view symbol)
{
    return std::ranges::contains(chords, chordOf(symbol));
}

std::vector<Chord> sortedByName(std::vector<Chord> chords)
{
    std::ranges::sort(chords, {}, [](const Chord& chord) { return nameOf(chord); });
    return chords;
}

} // namespace

TEST_CASE("in scale after C", "[suggest]")
{
    CHECK(inCMajor("C") == chordsOf({"F", "Dm", "G", "Em", "Am", "Bdim"}));
}

TEST_CASE("in scale after F the flat-five chord comes last", "[suggest]")
{
    CHECK(inCMajor("F") == chordsOf({"G", "Dm", "Am", "C", "Em", "Bdim"}));
}

TEST_CASE("diminished chords come last in a minor key", "[suggest]")
{
    const auto suggestions = suggest("Am", key(Letter::A, kNatural, "aeolian"), SuggestionPool::InScale);
    CHECK(suggestedChords(suggestions) == chordsOf({"Dm", "Em", "G", "C", "F", "Bdim"}));
}

TEST_CASE("a seventh seed gets seventh candidates", "[suggest]")
{
    std::vector<Chord> sevenths;
    for (const auto& [degree, chord] : diatonicChords(key(Letter::C, kNatural, "major"), Stack::Sevenths))
    {
        if (chord != chordOf("G7"))
        {
            sevenths.push_back(chord);
        }
    }
    CHECK(sortedByName(inCMajor("G7")) == sortedByName(sevenths));
}

TEST_CASE("a slash seed is suggested like its plain chord", "[suggest]")
{
    CHECK(inCMajor("C/E") == inCMajor("C"));
}

TEST_CASE("candidates contained in the seed are left out", "[suggest]")
{
    CHECK_FALSE(containsChord(inCMajor("Cadd9"), "C"));
    const auto afterNinth = inCMajor("G9");
    CHECK_FALSE(containsChord(afterNinth, "G7"));
    CHECK_FALSE(containsChord(afterNinth, "Bm7b5"));
    CHECK(containsChord(inCMajor("Csus4"), "C"));
}

TEST_CASE("an off-scale seed skips function flow", "[suggest]")
{
    CHECK(inCMajor("Bb") == chordsOf({"C", "Dm", "G", "F", "Am", "Em", "Bdim"}));
}

TEST_CASE("a seed with an outside note is off-scale", "[suggest]")
{
    CHECK(inCMajor("C7") == chordsOf({"Fmaj7", "Dm7", "Em7", "Am7", "G7", "Cmaj7", "Bm7b5"}));
}

TEST_CASE("degrees and sources are reported", "[suggest]")
{
    const auto suggestions = suggest("C", key(Letter::C, kNatural, "major"), SuggestionPool::InScale);
    REQUIRE_FALSE(suggestions.empty());
    CHECK(suggestions.front().degree == kSubdominant);
    CHECK(suggestions.front().source == SuggestionSource::Diatonic);
}
