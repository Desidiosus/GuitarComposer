// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/SketchChord.h"

#include "MidiPitches.h"
#include "TestHelpers.h"
#include "engine/guitar/Voicing.h"
#include "engine/guitar/instrument/Tuning.h"
#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <optional>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr std::int32_t kCapoTwo = 2;

SketchChord gSharpMinor()
{
    return {.midiNotes = {kGSharp2, kDSharp3, kGSharp3, kB3, kDSharp4, kGSharp4}, .name = chordOf("G#m")};
}

} // namespace

TEST_CASE("a chord needs one to eight notes in order within MIDI", "[sketch-chord]")
{
    for (const auto& notes : std::vector{{},
                                         std::vector(kMaxChordNotes + 1, kC3),
                                         {theory::kLowestMidiNote - 1},
                                         {theory::kHighestMidiNote + 1},
                                         {kE3, kC3}})
    {
        CHECK_FALSE(hasPlayableNotes({.midiNotes = notes}));
    }
    CHECK(hasPlayableNotes({.midiNotes = {kC3}}));
    CHECK(hasPlayableNotes({.midiNotes = {kC3, kC3}}));
}

TEST_CASE("an agreeing name is shown respelled in the key", "[sketch-chord]")
{
    CHECK(shownChord(gSharpMinor(), key(theory::Letter::A, theory::kFlat, "major"), shippedCatalogue(),
                     theory::DisplayOptions{}) == chordOf("Abm"));
}

TEST_CASE("an agreeing name keeps its spelling without a key", "[sketch-chord]")
{
    CHECK(shownChord(gSharpMinor(), std::nullopt, shippedCatalogue(), theory::DisplayOptions{}) == chordOf("G#m"));
}

TEST_CASE("a sketch chord follows the flats spelling setting", "[sketch-chord]")
{
    constexpr theory::DisplayOptions kFlats{.spelling = theory::SpellingPolicy::Flats};
    const std::vector cSharpNotes{kCSharp3, kF3, kGSharp3};

    CHECK(shownChord({.midiNotes = cSharpNotes}, std::nullopt, shippedCatalogue(), kFlats) == chordOf("Db"));
    CHECK(shownChord({.midiNotes = cSharpNotes, .name = chordOf("C#")}, std::nullopt, shippedCatalogue(), kFlats) ==
          chordOf("Db"));
}

TEST_CASE("a chord without an agreeing name is named from its notes", "[sketch-chord]")
{
    const auto cMajor = key(theory::Letter::C, theory::kNatural, "major");

    CHECK(shownChord({.midiNotes = {kC3, kE3, kG3}}, cMajor, shippedCatalogue(), theory::DisplayOptions{}) ==
          chordOf("C"));
    CHECK(shownChord({.midiNotes = {kC3, kE3, kG3}, .name = chordOf("Cmaj7")}, cMajor, shippedCatalogue(),
                     theory::DisplayOptions{}) == chordOf("C"));
}

TEST_CASE("a grip counts only while it plays the chord's notes", "[sketch-chord]")
{
    const SketchChord em{.midiNotes = {kE2, kB2, kE3, kG3, kB3, kE4}, .shape = guitar::Shape{{0, 2, 2, 0, 0, 0}}};
    const auto sevenStrings = guitar::parseTuning("B1 E2 A2 D3 G3 B3 E4").value();

    CHECK(playableShape(em, guitar::standardTuning(), 0) == em.shape);
    CHECK_FALSE(playableShape(em, guitar::standardTuning(), kCapoTwo).has_value());
    CHECK_FALSE(playableShape(em, sevenStrings, 0).has_value());
    CHECK_FALSE(playableShape({.midiNotes = em.midiNotes}, guitar::standardTuning(), 0).has_value());
}

TEST_CASE("a chord from a name keeps the name and plays its shape", "[sketch-chord]")
{
    const auto named = chordFromName(chordOf("Bm7/D"), shippedCatalogue(), guitar::Setup{});

    CHECK(named.name == chordOf("Bm7/D"));
    CHECK(hasPlayableNotes(named));
    REQUIRE(named.shape.has_value());
    CHECK(playableShape(named, guitar::standardTuning(), 0) == named.shape);
    CHECK(shownChord(named, std::nullopt, shippedCatalogue(), theory::DisplayOptions{}) == chordOf("Bm7/D"));
}

TEST_CASE("a chord from a name with no shape keeps sorted plain notes", "[sketch-chord]")
{
    guitar::Setup firstFretOnly;
    firstFretOnly.profile.highestFret = 1;
    auto plainNotes = guitar::blockVoicing(chordOf("C#"));
    std::ranges::sort(plainNotes);

    const auto named = chordFromName(chordOf("C#"), shippedCatalogue(), firstFretOnly);

    CHECK_FALSE(named.shape.has_value());
    CHECK(named.midiNotes == plainNotes);
    CHECK(hasPlayableNotes(named));
}
