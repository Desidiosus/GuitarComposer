// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "TestHelpers.h"
#include "engine/guitar/Voicing.h"
#include "engine/sketch/Section.h"
#include "engine/sketch/Sketch.h"

#include <catch2/catch_tostring.hpp>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace testdata
{

inline const guitarcomposer::theory::Meter kCommonTime;
inline constexpr double kCommonTimeBarBeats = 4.0;

inline guitarcomposer::sketch::SketchChord sketchChord(const std::string_view symbol)
{
    const auto chord = chordOf(symbol);
    return {.midiNotes = guitarcomposer::guitar::blockVoicing(chord), .name = chord};
}

inline guitarcomposer::sketch::ChordSlot slot(const std::string_view symbol, const double length)
{
    return {.chord = sketchChord(symbol), .lengthBeats = length};
}

inline guitarcomposer::sketch::ChordSlot noChord(const double length)
{
    return {.lengthBeats = length};
}

inline guitarcomposer::sketch::Ending ending(const std::size_t slotCount, std::set<std::int32_t> passes)
{
    return {.slotCount = slotCount, .passes = std::move(passes)};
}

inline guitarcomposer::sketch::Sketch withSectionIds(guitarcomposer::sketch::Sketch sketch)
{
    for (auto& section : sketch.sections)
    {
        section.id = guitarcomposer::sketch::newSectionId();
    }
    return sketch;
}

inline guitarcomposer::sketch::Section fourChords()
{
    return {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                      slot("D", kCommonTimeBarBeats)}};
}

inline guitarcomposer::sketch::Section fullSection()
{
    guitarcomposer::sketch::Section section;
    section.slots.assign(guitarcomposer::sketch::kMaxSlotsPerSection, slot("C", 1.0));
    return section;
}

inline guitarcomposer::sketch::Section withRepeat(guitarcomposer::sketch::Section section,
                                                  guitarcomposer::sketch::Repeat repeat)
{
    section.repeat = std::move(repeat);
    return section;
}

} // namespace testdata

template <> struct Catch::StringMaker<guitarcomposer::sketch::ChordSlot>
{
    static std::string chordText(const guitarcomposer::sketch::ChordSlot& slot)
    {
        if (!slot.chord)
        {
            return "N.C.";
        }
        if (slot.chord->name)
        {
            return testdata::nameOf(*slot.chord->name);
        }
        return StringMaker<std::vector<std::int32_t>>::convert(slot.chord->midiNotes);
    }

    static std::string convert(const guitarcomposer::sketch::ChordSlot& slot)
    {
        return chordText(slot) + " for " + StringMaker<double>::convert(slot.lengthBeats);
    }
};

template <> struct Catch::StringMaker<guitarcomposer::sketch::Ending>
{
    static std::string convert(const guitarcomposer::sketch::Ending& ending)
    {
        return std::to_string(ending.slotCount) + " slots on passes " +
               StringMaker<std::set<std::int32_t>>::convert(ending.passes);
    }
};

template <> struct Catch::StringMaker<guitarcomposer::sketch::Repeat>
{
    static std::string convert(const guitarcomposer::sketch::Repeat& repeat)
    {
        return "body from " + std::to_string(repeat.startSlot) + " for " + std::to_string(repeat.bodySlotCount) +
               " slots x" + std::to_string(repeat.passCount) + " endings " +
               StringMaker<std::vector<guitarcomposer::sketch::Ending>>::convert(repeat.endings);
    }
};
