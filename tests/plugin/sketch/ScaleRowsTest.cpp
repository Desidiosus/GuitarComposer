// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleRows.h"

#include "TestHelpers.h"
#include "engine/theory/Constants.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string_view>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

constexpr std::int32_t kPitchClassE = 4;

theory::ScaleMaterial materialOf(const std::initializer_list<std::string_view> symbols)
{
    return {.chords = chordsOf(symbols)};
}

} // namespace

TEST_CASE("chords rank the rows and count what fits", "[scale-rows]")
{
    const auto rows = scaleRows(materialOf({"C", "F", "G", "C"}), {}, shippedCatalogue());

    REQUIRE_FALSE(rows.empty());
    CHECK(rows.front().name == "C Major");
    CHECK(rows.front().notesFit == "7 of 7");
    CHECK(rows.front().chordsFit == "4 of 4");
    CHECK(rows.front().mode == "Major 1st");
    CHECK(rows.front().scale == key(theory::Letter::C, 0, "major"));
}

TEST_CASE("a note outside the scale counts against it", "[scale-rows]")
{
    const auto rows = scaleRows(materialOf({"C", "F", "G", "Bb"}), {}, shippedCatalogue());

    const auto cMajor = std::ranges::find(rows, key(theory::Letter::C, 0, "major"), &ScaleRow::scale);
    REQUIRE(cMajor != rows.end());
    CHECK(cMajor->notesFit == "7 of 8");
    CHECK(cMajor->chordsFit == "3 of 4");
}

TEST_CASE("without chords every scale is listed with blank counts", "[scale-rows]")
{
    const auto rows = scaleRows({}, {}, shippedCatalogue());

    CHECK(rows.size() == static_cast<std::size_t>(theory::kSemitonesPerOctave) * shippedCatalogue().scales().size());
    REQUIRE_FALSE(rows.empty());
    CHECK(rows.front().notesFit.empty());
    CHECK(rows.front().chordsFit.empty());
}

TEST_CASE("search keeps matching names only", "[scale-rows]")
{
    const auto rows = scaleRows({}, {.nameSearch = "dorian"}, shippedCatalogue());

    REQUIRE_FALSE(rows.empty());
    CHECK(std::ranges::all_of(rows, [](const ScaleRow& row) { return row.scale.type().name.contains("Dorian"); }));
}

TEST_CASE("a search with no match lists nothing", "[scale-rows]")
{
    CHECK(scaleRows(materialOf({"C", "G"}), {.nameSearch = "zzz"}, shippedCatalogue()).empty());
}

TEST_CASE("root and family narrow the rows", "[scale-rows]")
{
    const auto rows = scaleRows({}, {.root = kPitchClassE, .family = "major"}, shippedCatalogue());

    REQUIRE_FALSE(rows.empty());
    CHECK(std::ranges::all_of(
        rows, [](const ScaleRow& row)
        { return row.scale.tonic().pitchClass() == kPitchClassE && row.scale.type().family == "major"; }));
}
