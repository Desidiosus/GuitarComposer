// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/pitch/Note.h"
#include "engine/theory/pitch/Pitch.h"

#include <cstdint>

namespace guitarcomposer::theory
{

enum class SymbolStyle : std::uint8_t
{
    Pop,
    Jazz,
    Long,
    Harte
};

enum class SpellingPolicy : std::uint8_t
{
    ScaleAware,
    Sharps,
    Flats
};

enum class NumeralReference : std::uint8_t
{
    MajorOfTonic,
    CurrentScale
};

enum class InversionStyle : std::uint8_t
{
    FiguredBass,
    SlashDegree
};

struct DisplayOptions
{
    SymbolStyle symbolStyle = SymbolStyle::Pop;
    Accidentals accidentals = Accidentals::Ascii;
    bool showSlashBass = true;
    SpellingPolicy spelling = SpellingPolicy::ScaleAware;
    OctaveConvention octaves = OctaveConvention::MiddleC4;
    NumeralReference numeralReference = NumeralReference::CurrentScale;
    InversionStyle inversionStyle = InversionStyle::FiguredBass;
    bool secondaryNumerals = true;

    bool operator==(const DisplayOptions&) const = default;
};

} // namespace guitarcomposer::theory
