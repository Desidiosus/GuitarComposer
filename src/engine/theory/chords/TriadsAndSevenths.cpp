// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/TriadsAndSevenths.h"

#include <algorithm>
#include <array>

namespace guitarcomposer::theory
{

std::span<const TriadOrSeventhFormula> triadAndSeventhFormulas()
{
    static const std::array<TriadOrSeventhFormula, 10> kFormulas{{
        {TriadOrSeventh::MajorTriad, {kPerfectUnison, kMajorThird, kPerfectFifth}},
        {TriadOrSeventh::MinorTriad, {kPerfectUnison, kMinorThird, kPerfectFifth}},
        {TriadOrSeventh::DiminishedTriad, {kPerfectUnison, kMinorThird, kDiminishedFifth}},
        {TriadOrSeventh::AugmentedTriad, {kPerfectUnison, kMajorThird, kAugmentedFifth}},
        {TriadOrSeventh::Dominant7, {kPerfectUnison, kMajorThird, kPerfectFifth, kMinorSeventh}},
        {TriadOrSeventh::Major7, {kPerfectUnison, kMajorThird, kPerfectFifth, kMajorSeventh}},
        {TriadOrSeventh::Minor7, {kPerfectUnison, kMinorThird, kPerfectFifth, kMinorSeventh}},
        {TriadOrSeventh::HalfDiminished7, {kPerfectUnison, kMinorThird, kDiminishedFifth, kMinorSeventh}},
        {TriadOrSeventh::Diminished7, {kPerfectUnison, kMinorThird, kDiminishedFifth, kDiminishedSeventh}},
        {TriadOrSeventh::MinorMajor7, {kPerfectUnison, kMinorThird, kPerfectFifth, kMajorSeventh}},
    }};
    return kFormulas;
}

std::optional<TriadOrSeventh> triadOrSeventhWithFormula(const std::span<const Interval> formula)
{
    for (const auto& [quality, qualityFormula] : triadAndSeventhFormulas())
    {
        if (std::ranges::equal(qualityFormula, formula))
        {
            return quality;
        }
    }
    return std::nullopt;
}

bool isTriad(const TriadOrSeventh quality)
{
    return quality <= TriadOrSeventh::AugmentedTriad;
}

} // namespace guitarcomposer::theory
