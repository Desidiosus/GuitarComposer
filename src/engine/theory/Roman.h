// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Errors.h"
#include "engine/theory/Scale.h"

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
    int degree = 1;
    int alteration = 0;

    bool operator==(const SecondaryTarget&) const = default;
};

struct RomanNumeral
{
    std::string text;
    int degree = 1;
    int alteration = 0;
    int inversion = 0;
    bool upperCase = true;
    FunctionName function = FunctionName::Tonic;
    bool fellBack = false;
    std::optional<SecondaryTarget> secondary;
};

RomanNumeral romanNumeral(const Chord& chord, const Scale& key, const Catalogue& catalogue,
                          const DisplayOptions& options);

std::expected<std::vector<Chord>, ParseError> parseRoman(std::string_view text, const Scale& key,
                                                         const Catalogue& catalogue,
                                                         const DisplayOptions& options);

} // namespace guitarcomposer::theory
