// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/instrument/Tuning.h"
#include "engine/guitar/shapes/NotePlacement.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/progression/Chord.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

enum class NoteRole : std::uint8_t
{
    Plain,
    Outside,
    InScale,
    Root
};

NoteRole noteRole(std::int32_t pitchClass, const std::optional<theory::Scale>& scale);

struct FretboardChord
{
    std::vector<std::int32_t> midiNotes;
    std::optional<guitar::Shape> shape;
    std::optional<guitar::NoPlacement> problem;

    bool operator==(const FretboardChord&) const = default;
};

FretboardChord fretboardChordOf(const progression::Chord& chord, const guitar::Profile& fretboard);

enum class CellFill : std::uint8_t
{
    None,
    ChordPitch,
    Hovered,
    Played
};

enum class FretEdit : std::uint8_t
{
    None,
    Add,
    Remove,
    Move
};

struct FretClick
{
    /// 0 is the thickest string.
    std::int32_t string = 0;
    /// Counted from the capo.
    std::int32_t fret = 0;
    std::int32_t midi = 0;
};

CellFill cellFill(const std::optional<FretboardChord>& chord, std::int32_t string, std::int32_t fretFromCapo,
                  std::int32_t midi, std::optional<std::int32_t> hoveredMidi);

FretEdit fretEditAt(const std::optional<FretboardChord>& chord, std::int32_t string, std::int32_t fretFromCapo);

/// \p noteText is the hint for the note itself. \p clickName is what the platform calls the edit click.
std::string editHint(const FretboardChord& chord, const FretClick& click, std::string_view noteText,
                     std::string_view clickName, const guitar::Tuning& tuning,
                     const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display);

std::string noteLabel(std::int32_t pitchClass, const std::optional<theory::Scale>& scale,
                      const theory::DisplayOptions& display);

std::optional<std::int32_t> octaveNumber(std::int32_t midi, const std::optional<theory::Scale>& scale);

/// \p string 0 is the thickest string.
std::string noteHint(const guitar::Tuning& tuning, std::int32_t string, std::int32_t fretFromNut, std::int32_t midi,
                     const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display);

} // namespace guitarcomposer::plugin
