// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Errors.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::theory
{

enum class FunctionName : std::uint8_t
{
    Tonic,
    Supertonic,
    Mediant,
    Subdominant,
    Dominant,
    Submediant,
    Subtonic,
    LeadingTone
};

std::string_view functionNameText(FunctionName name);

struct SecondaryTarget
{
    std::int32_t degree = 1;
    std::int32_t alteration = 0;

    bool operator==(const SecondaryTarget&) const = default;
};

struct NumeralText
{
    std::string base{};
    std::string raised{};
    std::string target{};

    std::string text() const { return base + raised + target; }
    bool empty() const { return base.empty(); }

    bool operator==(const NumeralText&) const = default;
};

struct RomanNumeral
{
    NumeralText parts;
    std::int32_t degree = 1;
    std::int32_t alteration = 0;
    std::int32_t inversion = 0;
    bool upperCase = true;
    FunctionName function = FunctionName::Tonic;
    bool fellBack = false;
    std::optional<SecondaryTarget> secondary;

    std::string text() const { return parts.text(); }
};

RomanNumeral romanNumeral(const Chord& chord, const Scale& key, const Catalogue& catalogue,
                          const DisplayOptions& options);

std::expected<std::vector<Chord>, ParseError> parseRoman(std::string_view text, const Scale& key,
                                                         const Catalogue& catalogue, const DisplayOptions& options);

} // namespace guitarcomposer::theory
