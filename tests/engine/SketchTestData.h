// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "TestHelpers.h"
#include "engine/sketch/Section.h"

#include <catch2/catch_tostring.hpp>
#include <string>
#include <string_view>

namespace testdata
{

inline const guitarcomposer::analysis::Meter kCommonTime;

inline guitarcomposer::sketch::SketchChord sketchChord(const std::string_view symbol)
{
    return {.identity = chordOf(symbol)};
}

inline guitarcomposer::sketch::ChordSlot slot(const std::string_view symbol, const double length)
{
    return {.chord = sketchChord(symbol), .lengthBeats = length};
}

inline guitarcomposer::sketch::ChordSlot noChord(const double length)
{
    return {.lengthBeats = length};
}

} // namespace testdata

template <> struct Catch::StringMaker<guitarcomposer::sketch::ChordSlot>
{
    static std::string convert(const guitarcomposer::sketch::ChordSlot& slot)
    {
        const auto name = slot.chord ? testdata::nameOf(slot.chord->identity) : std::string("N.C.");
        return name + " for " + Catch::StringMaker<double>::convert(slot.lengthBeats);
    }
};
