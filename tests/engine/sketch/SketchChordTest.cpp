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

TEST_CASE("a chord from played notes takes the closest shape", "[sketch-chord]")
{
    const std::vector<std::int32_t> barreC{kC3, kG3, kC4, kE4, kG4, kC5};

    const auto played = chordFromPlayed(chordOf("C"), barreC, shippedCatalogue(), guitar::Setup{});

    CHECK(played.name == chordOf("C"));
    REQUIRE(played.shape.has_value());
    CHECK(played.midiNotes == barreC);
}

TEST_CASE("a chord from a single played note keeps its note", "[sketch-chord]")
{
    const auto played = chordFromPlayed(chordOf("E"), std::vector{kE4}, shippedCatalogue(), guitar::Setup{});

    CHECK(played.midiNotes == std::vector{kE4});
    CHECK_FALSE(played.shape.has_value());
}

TEST_CASE("a shapeless chord from played notes keeps them sorted", "[sketch-chord]")
{
    guitar::Setup openStringsOnly;
    openStringsOnly.profile.highestFret = 0;

    const auto played =
        chordFromPlayed(chordOf("C#"), std::vector{kCSharp4, kF3, kGSharp3}, shippedCatalogue(), openStringsOnly);

    CHECK_FALSE(played.shape.has_value());
    CHECK(played.midiNotes == std::vector{kF3, kGSharp3, kCSharp4});
}

TEST_CASE("a shapeless chord with more notes than strings gets a block voicing", "[sketch-chord]")
{
    guitar::Setup openStringsOnly;
    openStringsOnly.profile.highestFret = 0;
    const std::vector<std::int32_t> cluster{37, 41, 44, 49, 53, 56, 61, 65, 68, 73};
    auto plainNotes = guitar::blockVoicing(chordOf("C#"));
    std::ranges::sort(plainNotes);

    const auto played = chordFromPlayed(chordOf("C#"), cluster, shippedCatalogue(), openStringsOnly);

    CHECK_FALSE(played.shape.has_value());
    CHECK(played.midiNotes == plainNotes);
}

namespace
{

constexpr std::int32_t kNeckFrets = 22;
constexpr std::int32_t kHandSpan = 4;
constexpr std::int32_t kAString = 1;
constexpr std::int32_t kHighEString = 5;

SketchChord dMajor()
{
    return {.midiNotes = {kD3, kA3, kD4, kFSharp4},
            .shape = guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 2}},
            .name = chordOf("D")};
}

guitar::Profile board(const std::int32_t capo = 0, const std::int32_t lastFret = kNeckFrets)
{
    guitar::Profile profile;
    profile.capo = capo;
    profile.highestFret = lastFret;
    profile.maxSpan = kHandSpan;
    return profile;
}

std::optional<SketchChord> clickedOnD(const FretSpot spot)
{
    return editedAt(dMajor(), spot, board(), shippedCatalogue());
}

} // namespace

TEST_CASE("a grip that still plays the notes is the shown shape", "[sketch-chord]")
{
    CHECK(shownShape(dMajor(), board()) == *dMajor().shape);
}

TEST_CASE("a chord whose grip stopped fitting gets a placed shape", "[sketch-chord]")
{
    CHECK(shownShape(dMajor(), board(kCapoTwo)) ==
          guitar::Shape{{guitar::kMutedString, 3, guitar::kMutedString, 0, 1, 0}});
}

TEST_CASE("a stored grip past the last fret gets a placed shape", "[sketch-chord]")
{
    auto chord = dMajor();
    chord.shape = guitar::Shape{{10, 12, 12, 11, guitar::kMutedString, guitar::kMutedString}};
    constexpr std::int32_t kShortNeckFrets = 11;

    CHECK(shownShape(chord, board(0, kShortNeckFrets)) == *dMajor().shape);
}

TEST_CASE("a chord with a note below the strings has no shown shape", "[sketch-chord]")
{
    CHECK(shownShape({.midiNotes = {kD2, kA3}}, board()) ==
          std::unexpected(guitar::NoPlacement{.problem = guitar::PlacementProblem::TooLow, .midi = kD2, .clash = {}}));
}

TEST_CASE("adding a note on a silent string", "[sketch-chord]")
{
    const auto edited = clickedOnD({.string = kAString, .fret = 2});

    REQUIRE(edited.has_value());
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, 2, 0, 2, 3, 2}});
    CHECK(edited->midiNotes == std::vector{kB2, kD3, kA3, kD4, kFSharp4});
    CHECK_FALSE(edited->name.has_value());
}

TEST_CASE("clicking another fret moves the string's note", "[sketch-chord]")
{
    const auto edited = clickedOnD({.string = kHighEString, .fret = 3});

    REQUIRE(edited.has_value());
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 3}});
    CHECK(edited->midiNotes == std::vector{kD3, kA3, kD4, kG4});
}

TEST_CASE("clicking a played note takes it out", "[sketch-chord]")
{
    const auto edited = clickedOnD({.string = kHighEString, .fret = 2});

    REQUIRE(edited.has_value());
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, guitar::kMutedString}});
    CHECK(edited->midiNotes == std::vector{kD3, kA3, kD4});
}

TEST_CASE("a name that still fits the notes is kept", "[sketch-chord]")
{
    const auto edited = clickedOnD({.string = kAString, .fret = 5});

    REQUIRE(edited.has_value());
    CHECK(edited->midiNotes == std::vector{kD3, kD3, kA3, kD4, kFSharp4});
    CHECK(edited->name == chordOf("D"));
}

TEST_CASE("a rest becomes a one note chord", "[sketch-chord]")
{
    const auto edited = editedAt(std::nullopt, {.string = kAString, .fret = 2}, board(), shippedCatalogue());

    REQUIRE(edited.has_value());
    CHECK(edited->midiNotes == std::vector{kB2});
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, 2, guitar::kMutedString, guitar::kMutedString,
                                          guitar::kMutedString, guitar::kMutedString}});
    CHECK_FALSE(edited->name.has_value());
}

TEST_CASE("taking out the last note makes a rest", "[sketch-chord]")
{
    const SketchChord single{.midiNotes = {kB2},
                             .shape =
                                 guitar::Shape{{guitar::kMutedString, 2, guitar::kMutedString, guitar::kMutedString,
                                                guitar::kMutedString, guitar::kMutedString}}};

    CHECK_FALSE(editedAt(single, {.string = kAString, .fret = 2}, board(), shippedCatalogue()).has_value());
}

TEST_CASE("a chord with no shown shape is not edited", "[sketch-chord]")
{
    const SketchChord belowTheStrings{.midiNotes = {kD2, kA3}};

    CHECK(editedAt(belowTheStrings, {.string = kAString, .fret = 2}, board(), shippedCatalogue()) == belowTheStrings);
}
