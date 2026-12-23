// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "SessionTestData.h"
#include "plugin/chords/ChordRowLayout.h"

namespace testdata
{

inline constexpr float kBeatWidth = 36.0f;
inline constexpr float kSignWidth = 24.0f;
inline constexpr float kVisible = 1200.0f;
inline constexpr double kEighth = 0.5;
inline constexpr float kNearEdge = 6.0f;

inline guitarcomposer::plugin::ChordRowLayout layoutOf(const guitarcomposer::session::Section& section,
                                                       const double grid = kEighth)
{
    return guitarcomposer::plugin::layoutChordRow(section, kCommonTime, grid,
                                                  {.beatWidth = kBeatWidth, .signWidth = kSignWidth}, kVisible);
}

} // namespace testdata
