// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/Suggestions.h"

#include "ScaleChipHelpers.h"
#include "TestHelpers.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <ranges>
#include <string_view>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

std::vector<ScaleChip> chromaticAfterGInCMajor()
{
    return suggestionChips(chordOf("G"), cMajor(), theory::SuggestionPool::Chromatic, shippedCatalogue(), {});
}

std::vector<ScaleChip> afterAmInAMinorPentatonic()
{
    return suggestionChips(chordOf("Am"), key(theory::Letter::A, 0, "minor-pentatonic"),
                           theory::SuggestionPool::InScale, shippedCatalogue(), {});
}

const ScaleChip& chipFor(const std::vector<ScaleChip>& chips, const std::string_view symbol)
{
    const auto found = std::ranges::find(chips, chordOf(symbol), &ScaleChip::chord);
    REQUIRE(found != chips.end());
    return *found;
}

} // namespace

TEST_CASE("ideas are the top eight suggested chords in order", "[suggestions]")
{
    constexpr std::size_t kShownIdeas = 8;
    const auto suggestions =
        theory::suggestNextChords(chordOf("G"), cMajor(), theory::SuggestionPool::Chromatic, shippedCatalogue());
    const auto chips = chromaticAfterGInCMajor();

    REQUIRE(suggestions.size() > kShownIdeas);
    CHECK(chordsOf(chips) == (suggestions | std::views::take(kShownIdeas) |
                              std::views::transform(&theory::Suggestion::chord) | std::ranges::to<std::vector>()));
}

TEST_CASE("borrowed ideas get flat numerals and outside colours", "[suggestions]")
{
    const auto chips = chromaticAfterGInCMajor();

    CHECK(chipFor(chips, "C").numeral.text() == "I");
    CHECK(chipFor(chips, "C").fit == ScaleFit::Inside);
    CHECK(chipFor(chips, "Eb").numeral.text() == "bIII");
    CHECK(chipFor(chips, "Eb").fit == ScaleFit::Outside);
    CHECK(chipFor(chips, "Bb").fit == ScaleFit::OneNoteOutside);
}

TEST_CASE("pentatonic ideas get the parent scale's numerals", "[suggestions]")
{
    const auto chips = afterAmInAMinorPentatonic();

    CHECK(chipFor(chips, "G").numeral.text() == "VII");
    CHECK(chipFor(chips, "Bdim").numeral.text() == "ii°");
}

TEST_CASE("pentatonic ideas count outside notes against the pentatonic", "[suggestions]")
{
    const auto chips = afterAmInAMinorPentatonic();

    CHECK(chipFor(chips, "C").fit == ScaleFit::Inside);
    CHECK(chipFor(chips, "Dm").fit == ScaleFit::OneNoteOutside);
    CHECK(chipFor(chips, "Bdim").fit == ScaleFit::Outside);
}
