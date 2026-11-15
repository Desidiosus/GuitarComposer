// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>
#include <string>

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

/// \p string 0 is the thickest string.
std::string noteHint(const guitar::Tuning& tuning, std::int32_t string, std::int32_t boardFret, std::int32_t midi,
                     const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display);

} // namespace guitarcomposer::plugin
