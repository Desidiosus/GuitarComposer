// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ShapeGenerator.h"
#include "engine/theory/Chord.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Scale.h"
#include "plugin/InstrumentState.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr int kBassRegister = theory::kMiddleC - 2 * theory::kSemitonesPerOctave;
inline constexpr int kChordRegister = theory::kMiddleC - theory::kSemitonesPerOctave;
inline constexpr auto kNoPosition = "No guitar shape, played as a block chord";

inline std::vector<int> blockVoicing(const theory::Chord& chord)
{
    std::vector<int> notes;
    if (const auto bass = chord.bass())
    {
        notes.push_back(kBassRegister + bass->pitchClass());
    }
    const int root = kChordRegister + chord.root().pitchClass();
    for (const auto& interval : chord.formula())
    {
        notes.push_back(root + interval.semitones());
    }
    return notes;
}

struct VoicedChord
{
    std::vector<int> notes;
    std::optional<guitar::Shape> shape;
};

inline VoicedChord voiceChord(const theory::Chord& chord, const theory::Catalogue& catalogue,
                              const GuitarSetup& setup)
{
    auto best = guitar::bestShape(chord, setup.profile, setup.sources(catalogue, 1));
    if (!best)
    {
        return {.notes = blockVoicing(chord), .shape = std::nullopt};
    }
    const auto& profile = setup.profile;
    return {.notes = best->shape.midiNotes(profile.tuning, profile.capo), .shape = std::move(best->shape)};
}

struct VoicedChords
{
    std::vector<std::vector<int>> notes;
    std::vector<std::size_t> unplaced;
};

inline VoicedChords voiceChords(const std::vector<theory::Chord>& chords, const theory::Catalogue& catalogue,
                                const GuitarSetup& setup)
{
    VoicedChords voiced;
    for (std::size_t index = 0; index < chords.size(); ++index)
    {
        auto chord = voiceChord(chords[index], catalogue, setup);
        if (!chord.shape)
        {
            voiced.unplaced.push_back(index);
        }
        voiced.notes.push_back(std::move(chord.notes));
    }
    return voiced;
}

inline std::string noPositionLine(const std::string_view indent, const std::vector<std::string>& names,
                                  const std::vector<std::size_t>& unplaced)
{
    if (unplaced.empty())
    {
        return {};
    }
    std::string line = std::string(indent) + kNoPosition + ":";
    for (const auto index : unplaced)
    {
        line += " " + names[index];
    }
    return line + "\n";
}

inline std::vector<std::vector<int>> scaleRun(const theory::Scale& scale)
{
    const int tonic = theory::kMiddleC + scale.tonic().pitchClass();
    std::vector<std::vector<int>> run;
    for (const auto& interval : scale.type().formula)
    {
        run.push_back({tonic + interval.semitones()});
    }
    run.push_back({tonic + theory::kSemitonesPerOctave});
    return run;
}

} // namespace guitarcomposer::plugin
