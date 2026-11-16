// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChips.h"

#include "TestHelpers.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <ranges>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

std::vector<std::string> namesOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::name) | std::ranges::to<std::vector>();
}

std::vector<std::string> numeralsOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::numeral) | std::ranges::to<std::vector>();
}

std::vector<theory::Chord> chordsOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::chord) | std::ranges::to<std::vector>();
}

std::vector<ScaleFit> fitsOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::fit) | std::ranges::to<std::vector>();
}

} // namespace

TEST_CASE("E minor's chips are its triads with numerals", "[scale-chips]")
{
    const auto chips = scaleChips(key(theory::Letter::E, 0, "aeolian"), shippedCatalogue(), {});

    CHECK(namesOf(chips) == std::vector<std::string>{nameOf(chordOf("Em")), nameOf(chordOf("F#dim")),
                                                     nameOf(chordOf("G")), nameOf(chordOf("Am")), nameOf(chordOf("Bm")),
                                                     nameOf(chordOf("C")), nameOf(chordOf("D"))});
    CHECK(numeralsOf(chips) == std::vector<std::string>{"i", "ii°", "III", "iv", "v", "VI", "VII"});
    CHECK(chips[1].chord == chordOf("F#dim"));
}

TEST_CASE("A minor pentatonic gets the chips of A minor", "[scale-chips]")
{
    const auto chips = scaleChips(key(theory::Letter::A, 0, "minor-pentatonic"), shippedCatalogue(), {});

    CHECK(chordsOf(chips) == chordsOf(scaleChips(key(theory::Letter::A, 0, "aeolian"), shippedCatalogue(), {})));
    CHECK(numeralsOf(chips) == std::vector<std::string>{"i", "ii°", "III", "iv", "v", "VI", "VII"});
}

TEST_CASE("C major pentatonic gets the chips of C major", "[scale-chips]")
{
    const auto chips = scaleChips(key(theory::Letter::C, 0, "major-pentatonic"), shippedCatalogue(), {});

    CHECK(chordsOf(chips) == chordsOf(scaleChips(key(theory::Letter::C, 0, "major"), shippedCatalogue(), {})));
}

TEST_CASE("A minor pentatonic chips show the notes outside the pentatonic", "[scale-chips]")
{
    const auto pentatonic = key(theory::Letter::A, 0, "minor-pentatonic");
    using enum ScaleFit;

    CHECK(fitsOf(scaleChips(pentatonic, shippedCatalogue(), {})) ==
          std::vector{Inside, Outside, Inside, OneNoteOutside, OneNoteOutside, OneNoteOutside, OneNoteOutside});
}

TEST_CASE("a seven-note scale's triad chips are all inside", "[scale-chips]")
{
    CHECK(std::ranges::all_of(fitsOf(scaleChips(key(theory::Letter::C, 0, "major"), shippedCatalogue(), {})),
                              [](const ScaleFit fit) { return fit == ScaleFit::Inside; }));
}
