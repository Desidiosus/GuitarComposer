// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "TestHelpers.h"
#include "plugin/sketch/ScaleChips.h"

#include <initializer_list>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace testdata
{

inline std::vector<std::string> namesOf(const std::vector<guitarcomposer::plugin::ScaleChip>& chips)
{
    return chips | std::views::transform(&guitarcomposer::plugin::ScaleChip::name) | std::ranges::to<std::vector>();
}

inline std::vector<guitarcomposer::theory::Chord> chordsOf(const std::vector<guitarcomposer::plugin::ScaleChip>& chips)
{
    return chips | std::views::transform(&guitarcomposer::plugin::ScaleChip::chord) | std::ranges::to<std::vector>();
}

inline std::vector<std::string> numeralsOf(const std::vector<guitarcomposer::plugin::ScaleChip>& chips)
{
    return chips |
           std::views::transform([](const guitarcomposer::plugin::ScaleChip& chip) { return chip.numeral.text(); }) |
           std::ranges::to<std::vector>();
}

inline std::vector<std::string> namesOfChords(const std::initializer_list<std::string_view> symbols)
{
    return symbols | std::views::transform([](const std::string_view symbol) { return nameOf(chordOf(symbol)); }) |
           std::ranges::to<std::vector>();
}

inline guitarcomposer::theory::Scale cMajor()
{
    return key(guitarcomposer::theory::Letter::C, 0, "major");
}

} // namespace testdata
