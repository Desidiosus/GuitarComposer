// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/Voicing.h"

#include "engine/theory/Constants.h"
#include "plugin/audio/AuditionPlayer.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

theory::ScaleType scaleType(const std::initializer_list<theory::Interval> formula)
{
    theory::ScaleType type;
    type.formula = formula;
    return type;
}

} // namespace

TEST_CASE("a scale run climbs one octave from the tonic", "[voicing]")
{
    const auto major =
        scaleType({theory::kPerfectUnison, theory::kMajorSecond, theory::kMajorThird, theory::kPerfectFourth,
                   theory::kPerfectFifth, theory::kMajorSixth, theory::kMajorSeventh});
    CHECK(scaleRun(theory::Scale(theory::Note(theory::Letter::C, theory::kNatural), major)) ==
          std::vector<std::vector<std::int32_t>>{{60}, {62}, {64}, {65}, {67}, {69}, {71}, {72}});

    const auto minorPentatonic = scaleType({theory::kPerfectUnison, theory::kMinorThird, theory::kPerfectFourth,
                                            theory::kPerfectFifth, theory::kMinorSeventh});
    CHECK(scaleRun(theory::Scale(theory::Note(theory::Letter::A, theory::kNatural), minorPentatonic)) ==
          std::vector<std::vector<std::int32_t>>{{69}, {72}, {74}, {76}, {79}, {81}});
}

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
