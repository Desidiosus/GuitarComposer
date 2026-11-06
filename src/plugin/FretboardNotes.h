// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Tuning.h"
#include "engine/guitar/TuningCatalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Scale.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

enum class NoteRole : std::uint8_t
{
    Plain,
    Outside,
    InScale,
    Root,
    Chord
};

NoteRole noteRole(std::int32_t pitchClass, const std::optional<theory::Scale>& scale, bool inChord);

std::string noteLabel(std::int32_t pitchClass, const std::optional<theory::Scale>& scale,
                      const theory::DisplayOptions& display);

// `string` 0 is the thickest string.
std::string noteHint(const guitar::Tuning& tuning, std::int32_t string, std::int32_t boardFret, std::int32_t midi,
                     const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display);

std::vector<const guitar::Tuning*> menuTunings(const guitar::TuningCatalogue& catalogue);

} // namespace guitarcomposer::plugin
