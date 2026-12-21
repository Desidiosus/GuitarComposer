// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/pitch/Interval.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::theory
{

enum class TriadOrSeventh : std::uint8_t
{
    MajorTriad,
    MinorTriad,
    DiminishedTriad,
    AugmentedTriad,
    Dominant7,
    Major7,
    Minor7,
    HalfDiminished7,
    Diminished7,
    MinorMajor7
};

struct TriadOrSeventhFormula
{
    TriadOrSeventh quality;
    std::vector<Interval> formula;
};

std::span<const TriadOrSeventhFormula> triadAndSeventhFormulas();

std::optional<TriadOrSeventh> triadOrSeventhWithFormula(std::span<const Interval> formula);

bool isTriad(TriadOrSeventh quality);

} // namespace guitarcomposer::theory
