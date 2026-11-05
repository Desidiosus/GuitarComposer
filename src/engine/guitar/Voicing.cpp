// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Voicing.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::guitar
{

std::vector<std::int32_t> blockVoicing(const theory::Chord& chord)
{
    std::vector<std::int32_t> notes;
    if (const auto bass = chord.bass())
    {
        notes.push_back(kBassRegister + bass->pitchClass());
    }
    const std::int32_t root = kChordRegister + chord.root().pitchClass();
    for (const auto& interval : chord.formula())
    {
        notes.push_back(root + interval.semitones());
    }
    return notes;
}

VoicedChord voiceChord(const theory::Chord& chord, const theory::Catalogue& catalogue, const Setup& setup)
{
    auto best = bestShape(chord, setup.profile, setup.sources(catalogue, 1));
    if (!best)
    {
        return {.notes = blockVoicing(chord), .shape = std::nullopt};
    }
    return {.notes = best->shape.midiNotes(setup.profile), .shape = std::move(best->shape)};
}

VoicedChords voiceChords(const std::vector<theory::Chord>& chords, const theory::Catalogue& catalogue,
                         const Setup& setup)
{
    std::vector<VoicedChord> each;
    VoicedChords voiced;
    for (auto chord = chords.begin(); chord != chords.end(); ++chord)
    {
        const auto earlier = std::find(chords.begin(), chord, *chord);
        auto voicing = earlier != chord ? each[static_cast<std::size_t>(earlier - chords.begin())]
                                        : voiceChord(*chord, catalogue, setup);
        if (!voicing.shape)
        {
            voiced.unplaced.push_back(each.size());
        }
        voiced.notes.push_back(voicing.notes);
        each.push_back(std::move(voicing));
    }
    return voiced;
}

} // namespace guitarcomposer::guitar
