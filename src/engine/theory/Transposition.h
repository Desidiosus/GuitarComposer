// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

namespace guitarcomposer::theory
{

struct Progression
{
    Scale key;
    std::vector<Chord> chords;
};

enum class KeyChange : std::uint8_t
{
    Transpose,
    Relabel
};

enum class MappingError : std::uint8_t
{
    ScaleSizesDiffer,
    ChordTonesMerge
};

Progression transpose(std::span<const Chord> chords, const Scale& key, std::int32_t semitones);
Progression changeKey(std::span<const Chord> chords, const Scale& from, const Scale& to, KeyChange change);
std::vector<std::int32_t> transposeNotes(std::span<const std::int32_t> midiNotes, std::int32_t semitones);

std::expected<std::vector<std::int32_t>, MappingError> mapNotesToScale(std::span<const std::int32_t> midiNotes,
                                                                       const Scale& from, const Scale& to);
std::expected<Progression, MappingError> mapChordsToScale(std::span<const Chord> chords, const Scale& from,
                                                          const Scale& to);

} // namespace guitarcomposer::theory
