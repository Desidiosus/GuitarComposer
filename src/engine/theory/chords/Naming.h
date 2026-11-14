// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/chords/Chord.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace guitarcomposer::theory
{

enum class NameRule : std::uint8_t
{
    Dictionary,
    SingleNote,
    Dyad,
    Octave,
    TriadPlusExtras,
    Unknown
};

struct NoteInput
{
    PitchClassSet pitchClasses;
    std::int32_t bassPitchClass = 0;
    /// The number of different pitches. The same note on two strings counts once, but two notes an octave apart
    /// count twice.
    std::int32_t pitchCount = 0;

    static NoteInput fromMidi(std::span<const std::int32_t> midiNotes);
    static NoteInput fromPitchClasses(PitchClassSet pitchClasses, std::int32_t bassPitchClass);
};

struct ChordName
{
    Chord chord;
    const ChordQuality* quality = nullptr;
    NameRule rule = NameRule::Unknown;
    std::string text;
    bool exactMatch = false;
};

std::optional<ChordName> nameNotes(const NoteInput& input, const Catalogue& catalogue, const SpellingContext& context,
                                   const DisplayOptions& options);
ChordName describeChord(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options);
std::string renderName(const ChordName& name, const DisplayOptions& options);
std::string renderSymbol(const ChordQuality& quality, const DisplayOptions& options);

} // namespace guitarcomposer::theory
