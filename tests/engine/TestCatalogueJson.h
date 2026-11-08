// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"

#include <string>
#include <string_view>

namespace testdata
{

inline constexpr std::string_view kChordsJson = R"json({
  "format": "guitarcomposer.chords", "version": 1,
  "qualities": [
    {"id": "maj", "formula": ["1","3","5"], "symbol": {"pop": "", "jazz": "", "long": "major"}, "aliases": ["maj","M"], "complexity": 1},
    {"id": "m", "formula": ["1","b3","5"], "symbol": {"pop": "m", "jazz": "-", "long": "minor"}, "aliases": ["min","mi","-"], "complexity": 1, "minor": true},
    {"id": "dim", "formula": ["1","b3","b5"], "symbol": {"pop": "dim", "jazz": "°", "long": "diminished"}, "aliases": ["°","o"], "complexity": 2, "minor": true},
    {"id": "aug", "formula": ["1","3","#5"], "symbol": {"pop": "aug", "jazz": "+", "long": "augmented"}, "aliases": ["+"], "complexity": 2},
    {"id": "sus4", "formula": ["1","4","5"], "symbol": {"pop": "sus4", "long": "suspended fourth"}, "complexity": 2},
    {"id": "sus2", "formula": ["1","2","5"], "symbol": {"pop": "sus2", "long": "suspended second"}, "complexity": 2},
    {"id": "5", "formula": ["1","5"], "symbol": {"pop": "5", "long": "power chord"}, "complexity": 1},
    {"id": "6", "formula": ["1","3","5","6"], "symbol": {"pop": "6", "long": "major sixth"}, "complexity": 2},
    {"id": "m6", "formula": ["1","b3","5","6"], "symbol": {"pop": "m6", "jazz": "-6", "long": "minor sixth"}, "complexity": 2, "minor": true},
    {"id": "7", "formula": ["1","3","5","b7"], "optional": ["5"], "symbol": {"pop": "7", "long": "dominant seventh"}, "complexity": 2},
    {"id": "maj7", "formula": ["1","3","5","7"], "optional": ["5"], "symbol": {"pop": "maj7", "jazz": "Δ7", "long": "major seventh"}, "complexity": 2},
    {"id": "m7", "formula": ["1","b3","5","b7"], "optional": ["5"], "symbol": {"pop": "m7", "jazz": "-7", "long": "minor seventh"}, "complexity": 2, "minor": true},
    {"id": "m7b5", "formula": ["1","b3","b5","b7"], "symbol": {"pop": "m7b5", "jazz": "ø7", "long": "half-diminished seventh"}, "complexity": 3, "minor": true},
    {"id": "dim7", "formula": ["1","b3","b5","bb7"], "symbol": {"pop": "dim7", "jazz": "°7", "long": "diminished seventh"}, "complexity": 3, "minor": true},
    {"id": "mmaj7", "formula": ["1","b3","5","7"], "symbol": {"pop": "mmaj7", "jazz": "-Δ7", "long": "minor major seventh"}, "complexity": 3, "minor": true},
    {"id": "9", "formula": ["1","3","5","b7","9"], "optional": ["5"], "symbol": {"pop": "9", "long": "dominant ninth"}, "complexity": 3},
    {"id": "add9", "formula": ["1","3","5","9"], "symbol": {"pop": "add9", "long": "major added ninth"}, "complexity": 2},
    {"id": "7s9", "formula": ["1","3","5","b7","#9"], "optional": ["5"], "symbol": {"pop": "7#9", "long": "dominant seventh sharp nine"}, "complexity": 4}
  ]
})json";

inline constexpr std::string_view kScalesJson = R"json({
  "format": "guitarcomposer.scales", "version": 1,
  "scales": [
    {"id": "major", "name": "Major", "aliases": ["Ionian"], "family": "major", "parent": "major", "mode": 1, "commonness": 8, "formula": ["1","2","3","4","5","6","7"]},
    {"id": "dorian", "name": "Dorian", "family": "major", "parent": "major", "mode": 2, "commonness": 3, "formula": ["1","2","b3","4","5","6","b7"]},
    {"id": "phrygian", "name": "Phrygian", "family": "major", "parent": "major", "mode": 3, "commonness": 3, "formula": ["1","b2","b3","4","5","b6","b7"], "tags": ["dark", "exotic"]},
    {"id": "lydian", "name": "Lydian", "family": "major", "parent": "major", "mode": 4, "commonness": 3, "formula": ["1","2","3","#4","5","6","7"], "tags": ["bright", "dreamy"]},
    {"id": "mixolydian", "name": "Mixolydian", "family": "major", "parent": "major", "mode": 5, "commonness": 6, "formula": ["1","2","3","4","5","6","b7"]},
    {"id": "aeolian", "name": "Aeolian", "aliases": ["Natural minor","Minor"], "family": "major", "parent": "major", "mode": 6, "commonness": 8, "formula": ["1","2","b3","4","5","b6","b7"]},
    {"id": "locrian", "name": "Locrian", "family": "major", "parent": "major", "mode": 7, "commonness": 3, "formula": ["1","b2","b3","4","b5","b6","b7"]},
    {"id": "harmonic-minor", "name": "Harmonic minor", "family": "harmonic-minor", "parent": "harmonic-minor", "mode": 1, "commonness": 7, "formula": ["1","2","b3","4","5","b6","7"]},
    {"id": "melodic-minor", "name": "Melodic minor", "family": "melodic-minor", "parent": "melodic-minor", "mode": 1, "commonness": 7, "formula": ["1","2","b3","4","5","6","7"]},
    {"id": "major-pentatonic", "name": "Major pentatonic", "family": "pentatonic", "parent": "major-pentatonic", "mode": 1, "commonness": 5, "formula": ["1","2","3","5","6"]},
    {"id": "blues", "name": "Blues", "family": "blues", "parent": "blues", "mode": 1, "commonness": 4, "formula": ["1","b3","4","b5","5","b7"]}
  ]
})json";

inline constexpr std::string_view kMixolydianOnlyScalesJson = R"json({
  "format": "guitarcomposer.scales", "version": 1,
  "scales": [
    {"id": "mixolydian", "name": "Mixolydian", "family": "major", "parent": "major", "mode": 5, "commonness": 6, "formula": ["1","2","3","4","5","6","b7"]}
  ]
})json";

inline std::string chordsWith(const std::string& qualities)
{
    return R"({"format": "guitarcomposer.chords", "version": 1, "qualities": [)" + qualities + "]}";
}

inline constexpr std::string_view kNoScales = R"({"format": "guitarcomposer.scales", "version": 1, "scales": []})";
inline constexpr std::string_view kNoChords = R"({"format": "guitarcomposer.chords", "version": 1, "qualities": []})";

inline const std::string kValidQuality =
    R"({"id": "maj", "formula": ["1","3","5"], "symbol": {"pop": "", "long": "major"}, "complexity": 1})";

inline guitarcomposer::theory::Catalogue catalogue()
{
    return guitarcomposer::theory::Catalogue::fromJson(kChordsJson, kScalesJson).value();
}

inline const guitarcomposer::theory::Catalogue& testCatalogue()
{
    static const auto kLoaded = catalogue();
    return kLoaded;
}

inline const guitarcomposer::theory::Catalogue& mixolydianOnlyCatalogue()
{
    static const auto kLoaded =
        guitarcomposer::theory::Catalogue::fromJson(kChordsJson, kMixolydianOnlyScalesJson).value();
    return kLoaded;
}

} // namespace testdata
