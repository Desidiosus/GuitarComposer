// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/Voicing.h"

#include "engine/theory/Constants.h"
#include "plugin/audio/AuditionPlayer.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

TEST_CASE("a chord tone above the MIDI range plays as the top note", "[voicing]")
{
    using theory::Interval;
    const theory::Chord chord(theory::Note(theory::Letter::C, theory::kNatural),
                              {theory::kPerfectUnison, theory::kMajorThird, theory::kPerfectFifth, Interval(80)});
    const auto [events] =
        makeAuditionSnapshot(MidiClip{.name = "test", .chords = {guitar::blockVoicing(chord)}, .beatsPerChord = 1.0});

    std::vector<std::int32_t> noteOns;
    for (const auto& [beat, message] : events)
    {
        if (message.isNoteOn())
        {
            noteOns.push_back(message.getNoteNumber());
        }
    }
    CHECK(noteOns == std::vector<std::int32_t>{48, 52, 55, theory::kHighestMidiNote});
}
