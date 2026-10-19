// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "engine/theory/Scale.h"

#include <cstdint>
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

Progression transpose(std::span<const Chord> chords, const Scale& key, int semitones);
Progression changeKey(std::span<const Chord> chords, const Scale& from, const Scale& to, KeyChange change);
std::vector<int> transposeNotes(std::span<const int> midiNotes, int semitones);

} // namespace guitarcomposer::theory
