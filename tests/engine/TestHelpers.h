// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/pitch/Note.h"
#include "engine/theory/scales/Scale.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace testdata
{

using Tokens = std::vector<std::string>;

inline const guitarcomposer::theory::Catalogue& shippedCatalogue()
{
    static const auto kLoaded = guitarcomposer::theory::Catalogue::fromDirectory(GUITARCOMPOSER_DATA_DIR).value();
    return kLoaded;
}

inline guitarcomposer::theory::Scale key(const guitarcomposer::theory::Letter letter, const std::int32_t alteration,
                                         const std::string_view scaleId)
{
    return {guitarcomposer::theory::Note(letter, alteration), *shippedCatalogue().scale(scaleId)};
}

inline guitarcomposer::theory::Scale cMajor()
{
    return key(guitarcomposer::theory::Letter::C, 0, "major");
}

inline guitarcomposer::theory::Chord chordOf(const std::string_view text)
{
    const auto parsed = guitarcomposer::theory::parseChord(text);
    INFO("parsing " << text);
    REQUIRE(parsed.has_value());
    REQUIRE(std::holds_alternative<guitarcomposer::theory::Chord>(*parsed));
    return std::get<guitarcomposer::theory::Chord>(*parsed);
}

inline std::string nameOf(const guitarcomposer::theory::Chord& chord)
{
    return guitarcomposer::theory::describeChord(chord, shippedCatalogue(), {}).text;
}

inline std::vector<guitarcomposer::theory::Chord> chordsOf(const std::initializer_list<std::string_view> symbols)
{
    return symbols | std::views::transform(chordOf) | std::ranges::to<std::vector>();
}

inline Tokens tokensOf(const guitarcomposer::theory::Chord& chord)
{
    return chord.formula() |
           std::views::transform([](const guitarcomposer::theory::Interval& interval) { return interval.token(); }) |
           std::ranges::to<Tokens>();
}

inline Tokens formulaOf(const std::string_view text)
{
    return tokensOf(chordOf(text));
}

inline guitarcomposer::theory::ParseError errorOf(const std::string_view text)
{
    const auto parsed = guitarcomposer::theory::parseChord(text);
    INFO("parsing " << text);
    REQUIRE_FALSE(parsed.has_value());
    return parsed.error();
}

} // namespace testdata
