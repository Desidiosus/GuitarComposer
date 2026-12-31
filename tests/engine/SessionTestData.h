// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "TestHelpers.h"
#include "engine/guitar/Voicing.h"
#include "engine/session/Section.h"
#include "engine/session/Session.h"

#include <catch2/catch_tostring.hpp>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace testdata
{

inline const guitarcomposer::theory::Meter kCommonTime;
inline const guitarcomposer::theory::Meter kTwoFour{.changes = {{.numerator = 2}}};
inline const guitarcomposer::theory::Meter kThreeFour{.changes = {{.numerator = 3}}};
inline constexpr double kCommonTimeBarBeats = 4.0;
inline constexpr double kTwoBars = 2 * kCommonTimeBarBeats;
inline constexpr auto kBarsInFullSection = static_cast<std::size_t>(guitarcomposer::progression::kMaxBarsPerSection);
inline constexpr std::size_t kQuarterNotesInFullSection =
    kBarsInFullSection * static_cast<std::size_t>(guitarcomposer::theory::kCommonTimeBeats);

inline guitarcomposer::progression::Chord chordNamed(const std::string_view symbol)
{
    const auto chord = chordOf(symbol);
    return {.midiNotes = guitarcomposer::guitar::blockVoicing(chord), .name = chord};
}

inline guitarcomposer::progression::ChordSlot slot(const std::string_view symbol, const double length)
{
    return {.chord = chordNamed(symbol), .lengthBeats = length};
}

inline guitarcomposer::progression::ChordSlot noChord(const double length)
{
    return {.lengthBeats = length};
}

inline guitarcomposer::session::Session withSectionIds(guitarcomposer::session::Session session)
{
    for (auto& section : session.sections)
    {
        section.id = guitarcomposer::session::newSectionId();
    }
    return session;
}

inline guitarcomposer::session::Section fourChords()
{
    return {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats),
                      slot("D", kCommonTimeBarBeats)}};
}

inline guitarcomposer::session::Section unevenChords()
{
    return {.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats / 2),
                      slot("G", kCommonTimeBarBeats / 2), slot("D", kCommonTimeBarBeats)}};
}

inline guitarcomposer::session::Section oneBarChords(const std::size_t count)
{
    return {.slots = std::vector(count, slot("Em", kCommonTimeBarBeats))};
}

inline guitarcomposer::session::Section oneBarChords(const std::initializer_list<std::string_view> symbols)
{
    guitarcomposer::session::Section section;
    for (const auto symbol : symbols)
    {
        section.slots.push_back(slot(symbol, kCommonTimeBarBeats));
    }
    return section;
}

inline guitarcomposer::session::Section fullSection()
{
    guitarcomposer::session::Section section;
    section.slots.assign(kQuarterNotesInFullSection, slot("C", 1.0));
    return section;
}

inline guitarcomposer::session::Section withRepeat(guitarcomposer::session::Section section,
                                                   guitarcomposer::progression::Repeat repeat)
{
    section.repeat = std::move(repeat);
    return section;
}

inline std::vector<guitarcomposer::session::Section>
shortAndFullSectionsWith(const guitarcomposer::progression::Repeat& repeat)
{
    return {withRepeat(fourChords(), repeat), withRepeat(oneBarChords(kBarsInFullSection), repeat)};
}

} // namespace testdata

template <> struct Catch::StringMaker<guitarcomposer::progression::ChordSlot>
{
    static std::string chordText(const guitarcomposer::progression::ChordSlot& slot)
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

    static std::string convert(const guitarcomposer::progression::ChordSlot& slot)
    {
        return chordText(slot) + " for " + StringMaker<double>::convert(slot.lengthBeats);
    }
};

template <> struct Catch::StringMaker<guitarcomposer::progression::Repeat>
{
    static std::string convert(const guitarcomposer::progression::Repeat& repeat)
    {
        return "body from " + std::to_string(repeat.startSlot) + " for " + std::to_string(repeat.bodySlotCount) +
               " slots, first ending for " + std::to_string(repeat.firstEndingSlotCount) + " slots, x" +
               std::to_string(repeat.passCount);
    }
};
