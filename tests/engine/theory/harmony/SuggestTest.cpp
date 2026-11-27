// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Suggest.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/scales/Degrees.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <string_view>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

constexpr std::size_t kIdeasAfterAScaleChord = 13;
constexpr std::int32_t kSameSizeIdeasBeforeFlatFives = 5;
constexpr std::int32_t kOtherSizeIdeasBeforeFlatFives = 6;

std::vector<Suggestion> suggest(const std::string_view seed, const Scale& scale, const SuggestionPool pool)
{
    return suggestNextChords(chordOf(seed), scale, pool, shippedCatalogue());
}

std::vector<Chord> suggestedChords(const std::vector<Suggestion>& suggestions)
{
    return suggestions | std::views::transform(&Suggestion::chord) | std::ranges::to<std::vector>();
}

std::vector<Chord> inCMajor(const std::string_view seed)
{
    return suggestedChords(suggest(seed, key(Letter::C, kNatural, "major"), SuggestionPool::InScale));
}

bool containsChord(const std::vector<Chord>& chords, const std::string_view symbol)
{
    return std::ranges::contains(chords, chordOf(symbol));
}

std::vector<Suggestion> borrowedSuggestions(const std::vector<Suggestion>& suggestions)
{
    return suggestions |
           std::views::filter([](const Suggestion& suggestion)
                              { return suggestion.source == SuggestionSource::Borrowed; }) |
           std::ranges::to<std::vector>();
}

std::vector<Chord> borrowedOf(const std::vector<Suggestion>& suggestions)
{
    auto borrowed = borrowedSuggestions(suggestions);
    std::ranges::stable_sort(borrowed, {}, &Suggestion::degree);
    return suggestedChords(borrowed);
}

bool hasSeventh(const Chord& chord)
{
    return std::ranges::contains(chord.formula(), kSeventh, &Interval::number);
}

std::vector<Chord> triadsOf(const std::vector<Chord>& chords)
{
    return chords | std::views::filter([](const Chord& chord) { return !hasSeventh(chord); }) |
           std::ranges::to<std::vector>();
}

std::vector<Chord> seventhsOf(const std::vector<Chord>& chords)
{
    return chords | std::views::filter(hasSeventh) | std::ranges::to<std::vector>();
}

std::vector<Suggestion> triadSuggestionsOf(const std::vector<Suggestion>& suggestions)
{
    return suggestions |
           std::views::filter([](const Suggestion& suggestion) { return !hasSeventh(suggestion.chord); }) |
           std::ranges::to<std::vector>();
}

std::vector<std::int32_t> degreesOf(const std::vector<Suggestion>& suggestions)
{
    return suggestions | std::views::transform(&Suggestion::degree) | std::ranges::to<std::vector>();
}

} // namespace

TEST_CASE("in scale after C", "[suggest]")
{
    CHECK(triadsOf(inCMajor("C")) == chordsOf({"F", "Dm", "G", "Em", "Am", "Bdim"}));
}

TEST_CASE("in scale after F the flat-five chord comes last", "[suggest]")
{
    CHECK(triadsOf(inCMajor("F")) == chordsOf({"G", "Dm", "Am", "C", "Em", "Bdim"}));
}

TEST_CASE("diminished chords come last in a minor key", "[suggest]")
{
    const auto suggestions = suggest("Am", key(Letter::A, kNatural, "aeolian"), SuggestionPool::InScale);
    CHECK(triadsOf(suggestedChords(suggestions)) == chordsOf({"Dm", "Em", "G", "C", "F", "Bdim"}));
}

TEST_CASE("a seventh seed gets seventh candidates", "[suggest]")
{
    CHECK(seventhsOf(inCMajor("G7")) == chordsOf({"Cmaj7", "Am7", "Em7", "Dm7", "Fmaj7", "Bm7b5"}));
}

TEST_CASE("a slash seed is suggested like its plain chord", "[suggest]")
{
    CHECK(inCMajor("C/E") == inCMajor("C"));
}

TEST_CASE("only chords with the seed's own notes are left out", "[suggest]")
{
    CHECK(containsChord(inCMajor("Cadd9"), "C"));
    CHECK(containsChord(inCMajor("G9"), "G7"));
    CHECK_FALSE(containsChord(inCMajor("C"), "C"));
    CHECK_FALSE(containsChord(inCMajor("G7"), "G7"));
    CHECK(containsChord(inCMajor("Csus4"), "C"));
}

TEST_CASE("a chord holding every scale note still gets ideas", "[suggest]")
{
    CHECK(inCMajor("Dm13").size() == 14);
}

TEST_CASE("sevenths fill in after the triads of a triad seed", "[suggest]")
{
    const auto ideas = inCMajor("C");
    REQUIRE(ideas.size() == kIdeasAfterAScaleChord);
    CHECK(std::vector(ideas.begin(), ideas.begin() + kSameSizeIdeasBeforeFlatFives) ==
          chordsOf({"F", "Dm", "G", "Em", "Am"}));
    CHECK(std::ranges::all_of(ideas | std::views::drop(kSameSizeIdeasBeforeFlatFives) |
                                  std::views::take(kOtherSizeIdeasBeforeFlatFives),
                              hasSeventh));
    CHECK(std::vector(ideas.end() - 2, ideas.end()) == chordsOf({"Bdim", "Bm7b5"}));
}

TEST_CASE("triads fill in after the sevenths of a seventh seed", "[suggest]")
{
    const auto ideas = inCMajor("G7");
    REQUIRE(ideas.size() == kIdeasAfterAScaleChord);
    CHECK(std::vector(ideas.begin(), ideas.begin() + kSameSizeIdeasBeforeFlatFives) ==
          chordsOf({"Cmaj7", "Am7", "Em7", "Dm7", "Fmaj7"}));
    CHECK(std::ranges::none_of(ideas | std::views::drop(kSameSizeIdeasBeforeFlatFives) |
                                   std::views::take(kOtherSizeIdeasBeforeFlatFives),
                               hasSeventh));
    CHECK(std::vector(ideas.end() - 2, ideas.end()) == chordsOf({"Bm7b5", "Bdim"}));
}

TEST_CASE("an off-scale seed skips function flow", "[suggest]")
{
    CHECK(triadsOf(inCMajor("Bb")) == chordsOf({"C", "Dm", "G", "F", "Am", "Em", "Bdim"}));
}

TEST_CASE("a seed with an outside note is off-scale", "[suggest]")
{
    CHECK(seventhsOf(inCMajor("C7")) == chordsOf({"Fmaj7", "Dm7", "Em7", "Am7", "G7", "Cmaj7", "Bm7b5"}));
}

TEST_CASE("degrees and sources are reported", "[suggest]")
{
    const auto suggestions = suggest("C", key(Letter::C, kNatural, "major"), SuggestionPool::InScale);
    REQUIRE_FALSE(suggestions.empty());
    CHECK(suggestions.front().degree == kSubdominant);
    CHECK(suggestions.front().source == SuggestionSource::Diatonic);
}

TEST_CASE("chromatic after G in C major", "[suggest]")
{
    const auto suggestions = suggest("G", key(Letter::C, kNatural, "major"), SuggestionPool::Chromatic);
    CHECK(triadsOf(suggestedChords(suggestions)) ==
          chordsOf({"C", "Am", "Em", "Eb", "Ab", "Dm", "F", "Bb", "Fm", "Bdim"}));
    const auto borrowed = borrowedSuggestions(triadSuggestionsOf(suggestions));
    CHECK(suggestedChords(borrowed) == chordsOf({"Eb", "Ab", "Bb", "Fm"}));
    CHECK(degreesOf(borrowed) == std::vector{kMediant, kSubmediant, kSubtonic, kSubdominant});
}

TEST_CASE("a subtonic seed without a leading tone gets no pull to the tonic", "[suggest]")
{
    const auto suggestions = suggest("G", key(Letter::A, kNatural, "aeolian"), SuggestionPool::InScale);
    CHECK(triadsOf(suggestedChords(suggestions)) == chordsOf({"C", "Am", "Em", "Dm", "F", "Bdim"}));
}

TEST_CASE("chromatic in A minor borrows ii IV and V", "[suggest]")
{
    const auto suggestions = suggest("Am", key(Letter::A, kNatural, "aeolian"), SuggestionPool::Chromatic);
    CHECK(triadsOf(borrowedOf(suggestions)) == chordsOf({"Bm", "D", "E"}));
}

TEST_CASE("chromatic sevenths in A minor", "[suggest]")
{
    const auto suggestions = suggest("Am7", key(Letter::A, kNatural, "aeolian"), SuggestionPool::Chromatic);
    CHECK(seventhsOf(borrowedOf(suggestions)) == chordsOf({"Bm7", "Dmaj7", "E7"}));
}

TEST_CASE("chromatic in C altered borrows from major", "[suggest]")
{
    const auto suggestions = suggest("C", key(Letter::C, kNatural, "altered"), SuggestionPool::Chromatic);
    CHECK(triadsOf(borrowedOf(suggestions)) == chordsOf({"Dm", "F", "G"}));
}

TEST_CASE("mixolydian skips a borrowed chord it already has", "[suggest]")
{
    const auto suggestions = suggest("G", key(Letter::G, kNatural, "mixolydian"), SuggestionPool::Chromatic);
    CHECK(triadsOf(borrowedOf(suggestions)) == chordsOf({"Bb", "Cm", "Eb"}));
}

TEST_CASE("a minor pentatonic suggests like natural minor", "[suggest]")
{
    const auto pentatonic = key(Letter::A, kNatural, "minor-pentatonic");
    const auto naturalMinor = key(Letter::A, kNatural, "aeolian");
    for (const auto pool : {SuggestionPool::InScale, SuggestionPool::Chromatic})
    {
        CHECK(suggestedChords(suggest("Am", pentatonic, pool)) == suggestedChords(suggest("Am", naturalMinor, pool)));
    }
}

TEST_CASE("chromatic adds nothing without the parallel scale in the catalogue", "[suggest]")
{
    const auto& catalogue = mixolydianOnlyCatalogue();
    const Scale gMixolydian(Note(Letter::G, kNatural), *catalogue.scale("mixolydian"));
    const auto chromatic = suggestNextChords(chordOf("G"), gMixolydian, SuggestionPool::Chromatic, catalogue);
    CHECK(borrowedSuggestions(chromatic).empty());
    CHECK_FALSE(chromatic.empty());
}
