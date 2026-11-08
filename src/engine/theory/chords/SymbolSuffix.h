// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/pitch/Interval.h"

#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::theory
{

bool isMinor(const std::vector<Interval>& formula);
std::string_view majorSeventhMark(SymbolStyle style);

std::string chordSuffix(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options);

} // namespace guitarcomposer::theory
