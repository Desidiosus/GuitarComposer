// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "plugin/state/StateValues.h"

namespace guitarcomposer::plugin
{

inline constexpr Names<guitar::Difficulty, 4> kDifficultyLabels{{{guitar::Difficulty::Easy, "Easy"},
                                                                 {guitar::Difficulty::Medium, "Medium"},
                                                                 {guitar::Difficulty::Hard, "Hard"},
                                                                 {guitar::Difficulty::VeryHard, "Very hard"}}};

} // namespace guitarcomposer::plugin
