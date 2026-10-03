// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Spelling.h"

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
    PowerChord,
    Dyad,
    Octave,
    TriadPlusExtras,
    Unknown
};

struct NoteInput
{
    PitchClassSet pitchClasses;
    int bassPitchClass = 0;
    int noteCount = 0;

    static NoteInput fromMidi(std::span<const int> midiNotes);
    static NoteInput fromPitchClasses(PitchClassSet pitchClasses, int bassPitchClass);
};

struct ChordName
{
    Chord chord;
    const ChordQuality* quality = nullptr;
    NameRule rule = NameRule::Unknown;
    std::string text;
    bool exactMatch = false;
};

std::optional<ChordName> nameNotes(const NoteInput& input, const Catalogue& catalogue,
                                   const SpellingContext& context, const DisplayOptions& options);
ChordName describeChord(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options);
std::string renderName(const ChordName& name, const DisplayOptions& options);
std::string renderSymbol(const ChordQuality& quality, const DisplayOptions& options);

} // namespace guitarcomposer::theory
