// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordVariants.h"

#include "ScaleChipHelpers.h"
#include "TestHelpers.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

constexpr std::size_t kCommonChordCount = 22;

theory::Scale aMinor()
{
    return key(theory::Letter::A, 0, "aeolian");
}

std::vector<ScaleChip> variantsOf(const std::string_view symbol, const std::optional<theory::Scale>& scale)
{
    return chordVariants(chordOf(symbol), scale, shippedCatalogue(), {});
}

std::size_t countOf(const std::vector<ScaleChip>& variants, const ScaleFit fit)
{
    return static_cast<std::size_t>(std::ranges::count(variants, fit, &ScaleChip::fit));
}

} // namespace

TEST_CASE("Am's variants in A minor start with those in the scale", "[chord-variants]")
{
    const auto variants = variantsOf("Am", aMinor());

    CHECK(namesOf(variants) == namesOfChords({"Am", "A5", "Asus2", "Asus4", "A7sus4", "Am7", "Am9", "Am11", "Am(add9)",
                                              "A", "Am6", "A7", "A9", "Aadd9", "Adim", "Am7b5", "Aaug"}));
    CHECK(countOf(variants, ScaleFit::Inside) == 9);
    CHECK(countOf(variants, ScaleFit::OneNoteOutside) == 8);
}

TEST_CASE("the variants change with the root", "[chord-variants]")
{
    CHECK(variantsOf("Bdim", aMinor()).size() == 9);
    CHECK(variantsOf("C", aMinor()).size() == 16);
    CHECK(variantsOf("G", aMinor()).size() == 19);
}

TEST_CASE("a root outside the scale is the one note outside", "[chord-variants]")
{
    const auto variants = variantsOf("Bb", aMinor());

    CHECK_FALSE(variants.empty());
    CHECK(countOf(variants, ScaleFit::Inside) == 0);
    CHECK(countOf(variants, ScaleFit::OneNoteOutside) == variants.size());
}

TEST_CASE("a chord with more notes outside the scale is listed last", "[chord-variants]")
{
    const auto variants = variantsOf("Adim7", aMinor());

    CHECK(variants.size() == variantsOf("Am", aMinor()).size() + 1);
    CHECK(variants.back().chord == chordOf("Adim7"));
    CHECK(variants.back().fit == ScaleFit::Outside);
}

TEST_CASE("an uncommon chord in the scale is listed after the common ones in it", "[chord-variants]")
{
    const auto variants = variantsOf("Am7add11", aMinor());

    CHECK(variants[9].chord == chordOf("Am7add11"));
    CHECK(countOf(variants, ScaleFit::Inside) == 10);
}

TEST_CASE("a slash chord has the variants of the chord without its bass", "[chord-variants]")
{
    CHECK(variantsOf("Am/E", aMinor()) == variantsOf("Am", aMinor()));
    CHECK(variantsOf("Am/F#", aMinor()) == variantsOf("Am", aMinor()));
}

TEST_CASE("without a scale every common chord is a variant without a numeral", "[chord-variants]")
{
    const auto variants = variantsOf("Am", std::nullopt);

    CHECK(variants.size() == kCommonChordCount);
    CHECK(countOf(variants, ScaleFit::Inside) == kCommonChordCount);
    CHECK(std::ranges::all_of(variants, [](const ScaleChip& variant) { return variant.numeral.text().empty(); }));
}
