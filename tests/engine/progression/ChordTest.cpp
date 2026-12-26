// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Chord.h"

#include "GuitarTestData.h"
#include "MidiPitches.h"
#include "TestHelpers.h"
#include "engine/guitar/Voicing.h"
#include "engine/guitar/instrument/Tuning.h"
#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr std::int32_t kCapoTwo = 2;

progression::Chord gSharpMinor()
{
    return {.midiNotes = {kGSharp2, kDSharp3, kGSharp3, kB3, kDSharp4, kGSharp4}, .name = chordOf("G#m")};
}

} // namespace

TEST_CASE("a chord needs one to eight notes in order within MIDI", "[progression-chord]")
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

TEST_CASE("an agreeing name is shown respelled in the key", "[progression-chord]")
{
    CHECK(displayedName(gSharpMinor(), key(theory::Letter::A, theory::kFlat, "major"), shippedCatalogue(),
                        theory::DisplayOptions{}) == chordOf("Abm"));
}

TEST_CASE("an agreeing name keeps its spelling without a key", "[progression-chord]")
{
    CHECK(displayedName(gSharpMinor(), std::nullopt, shippedCatalogue(), theory::DisplayOptions{}) == chordOf("G#m"));
}

TEST_CASE("a chord without an agreeing name is named from its notes", "[progression-chord]")
{
    const auto cMajor = testdata::cMajor();

    CHECK(displayedName({.midiNotes = {kC3, kE3, kG3}}, cMajor, shippedCatalogue(), theory::DisplayOptions{}) ==
          chordOf("C"));
    CHECK(displayedName({.midiNotes = {kC3, kE3, kG3}, .name = chordOf("Cmaj7")}, cMajor, shippedCatalogue(),
                        theory::DisplayOptions{}) == chordOf("C"));
}

TEST_CASE("a saved shape counts only while it plays the chord's notes", "[progression-chord]")
{
    const progression::Chord em{.midiNotes = {kE2, kB2, kE3, kG3, kB3, kE4},
                                .shape = guitar::Shape{{0, 2, 2, 0, 0, 0}}};
    const auto sevenStrings = guitar::parseTuning("B1 E2 A2 D3 G3 B3 E4").value();

    CHECK(playableShape(em, guitar::standardTuning(), 0) == em.shape);
    CHECK_FALSE(playableShape(em, guitar::standardTuning(), kCapoTwo).has_value());
    CHECK_FALSE(playableShape(em, sevenStrings, 0).has_value());
    CHECK_FALSE(playableShape({.midiNotes = em.midiNotes}, guitar::standardTuning(), 0).has_value());
}

TEST_CASE("a chord from a name keeps the name and plays its shape", "[progression-chord]")
{
    const auto named = chordFromName(chordOf("Bm7/D"), shippedCatalogue(), guitar::VoicingSetup{});

    CHECK(named.name == chordOf("Bm7/D"));
    CHECK(hasPlayableNotes(named));
    REQUIRE(named.shape.has_value());
    CHECK(playableShape(named, guitar::standardTuning(), 0) == named.shape);
    CHECK(displayedName(named, std::nullopt, shippedCatalogue(), theory::DisplayOptions{}) == chordOf("Bm7/D"));
}

TEST_CASE("a chord from a name with no shape keeps sorted plain notes", "[progression-chord]")
{
    guitar::VoicingSetup firstFretOnly;
    firstFretOnly.profile.highestFret = 1;
    auto plainNotes = guitar::blockVoicing(chordOf("C#"));
    std::ranges::sort(plainNotes);

    const auto named = chordFromName(chordOf("C#"), shippedCatalogue(), firstFretOnly);

    CHECK_FALSE(named.shape.has_value());
    CHECK(named.midiNotes == plainNotes);
    CHECK(hasPlayableNotes(named));
}

namespace
{

struct PlayedNotesCase
{
    std::string_view chordName;
    std::vector<std::int32_t> notes;
    std::string_view expectedShape;
};

std::string shapeTextOf(const progression::Chord& chord)
{
    REQUIRE(chord.shape.has_value());
    return guitar::formatShape(*chord.shape);
}

guitar::VoicingSetup shippedSetup()
{
    guitar::VoicingSetup setup;
    setup.library = &shippedShapes();
    return setup;
}

progression::Chord chordFromCase(const PlayedNotesCase& playedCase, const guitar::VoicingSetup& setup = shippedSetup())
{
    return chordFromPlayed(chordOf(playedCase.chordName), playedCase.notes, shippedCatalogue(), setup);
}

} // namespace

TEST_CASE("a chord one hand can play keeps its played notes", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"C", {kC3, kE3, kG3, kC4, kE4}, "x32010"},
                                                              {"Cmaj7", {kC3, kE3, kG3, kB3}, "x3200x"},
                                                              {"Cmaj7", {kC3, kE3, kB3, kC4, kG4}, "x32503"},
                                                              {"Am/F#", {kFSharp2, kA3, kC4, kE4}, "2xx210"},
                                                              {"C", {kC3, kE3, kG3}, "x320xx"},
                                                              {"C5", {kC3, kG3, kC4}, "x355xx"}}));
    INFO(playedCase.chordName);

    const auto chord = chordFromCase(playedCase);

    CHECK(chord.name == chordOf(playedCase.chordName));
    CHECK(chord.midiNotes == playedCase.notes);
    CHECK(shapeTextOf(chord) == playedCase.expectedShape);
}

TEST_CASE("a playable chord ignores the difficulty and fret range settings", "[progression-chord]")
{
    const PlayedNotesCase barreC{"C", {kC3, kG3, kC4, kE4, kG4}, "x35553"};
    auto setup = shippedSetup();
    setup.profile.preferences.difficulties = guitar::DifficultySet::of({guitar::Difficulty::Easy});
    setup.profile.preferences.fretRange = guitar::FretRange{.low = 7, .high = 12};

    const auto chord = chordFromCase(barreC, setup);

    CHECK(chord.midiNotes == barreC.notes);
    CHECK(shapeTextOf(chord) == barreC.expectedShape);
}

TEST_CASE("a playable chord with a capo keeps its notes", "[progression-chord]")
{
    const PlayedNotesCase openCUpTwoFrets{"D", {kD3, kFSharp3, kA3, kD4, kFSharp4}, "x32010"};
    auto setup = shippedSetup();
    setup.profile.capo = kCapoTwo;

    const auto chord = chordFromCase(openCUpTwoFrets, setup);

    CHECK(chord.midiNotes == openCUpTwoFrets.notes);
    CHECK(shapeTextOf(chord) == openCUpTwoFrets.expectedShape);
}

TEST_CASE("a playable chord keeps its notes when the capo is out of range", "[progression-chord]")
{
    const PlayedNotesCase openC{"C", {kC3, kE3, kG3, kC4, kE4}, "x32010"};
    auto capoBelowNut = shippedSetup();
    capoBelowNut.profile.capo = -2;

    const auto chord = chordFromCase(openC, capoBelowNut);

    CHECK(chord.midiNotes == openC.notes);
    CHECK(shapeTextOf(chord) == openC.expectedShape);
}

TEST_CASE("an unplayable chord becomes a full shape with the nearest bass note", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"C", {kC2, kC4, kE4, kG4}, "x35553"},
                                                              {"C/E", {kE1, kC4, kE4, kG4}, "032010"},
                                                              {"Dm7", {kD3, kF3, kA3, kC4}, "xx0211"},
                                                              {"G7", {kG2, kB2, kD3, kF3}, "320001"},
                                                              {"C", {kC6, kE6, kG6}, "x32010"},
                                                              {"Cmaj7", {kC4, kE5, kG5, kB5}, "x-x-10-12-12-12"},
                                                              {"D", {kD2, kFSharp3, kA3}, "x54232"},
                                                              {"Adim", {kA3, kC5, kDSharp5}, "xx7545"}}));
    INFO(playedCase.chordName);

    const auto chord = chordFromCase(playedCase);

    CHECK(chord.name == chordOf(playedCase.chordName));
    CHECK(shapeTextOf(chord) == playedCase.expectedShape);
    CHECK(playableShape(chord, guitar::standardTuning(), 0) == chord.shape);
}

TEST_CASE("an unplayable chord gets the best ranked full shape on its lowest note", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"A", {kA2, kCSharp3, kE3, kE5}, "x02220"},
                                                              {"B", {kB2, kDSharp3, kFSharp3, kFSharp5}, "x24442"},
                                                              {"D", {kD3, kFSharp3, kA3, kFSharp5}, "xx0232"},
                                                              {"Gm", {kG2, kBFlat2, kD3, kG5}, "355333"}}));
    INFO(playedCase.chordName);

    CHECK(shapeTextOf(chordFromCase(playedCase)) == playedCase.expectedShape);
}

TEST_CASE("a chord beyond the max span or max fingers gets another shape", "[progression-chord]")
{
    const std::vector openCNotes{kC3, kE3, kG3, kC4, kE4};
    auto twoFretSpan = shippedSetup();
    twoFretSpan.profile.maxSpan = 2;
    auto twoFingers = shippedSetup();
    twoFingers.profile.maxFingers = 2;

    for (const auto& setup : {twoFretSpan, twoFingers})
    {
        INFO("max span " << setup.profile.maxSpan << ", max fingers " << setup.profile.maxFingers);
        CHECK(chordFromPlayed(chordOf("C"), openCNotes, shippedCatalogue(), setup).midiNotes != openCNotes);
    }
}

TEST_CASE("an unplayable chord gets a full shape when partial shapes are allowed", "[progression-chord]")
{
    const PlayedNotesCase unplayableA{"A", {kA3, kCSharp6, kE6}, "x02220"};
    auto setup = shippedSetup();
    setup.profile.preferences.partialShapes = true;

    CHECK(shapeTextOf(chordFromCase(unplayableA, setup)) == unplayableA.expectedShape);
}

TEST_CASE("without a full shape an unplayable chord gets the best shape", "[progression-chord]")
{
    auto twoFingers = shippedSetup();
    twoFingers.profile.maxFingers = 2;
    const PlayedNotesCase unplayableC7{"C7", {kC2, kE4, kG4, kBFlat4}, "8x8080"};

    CHECK(shapeTextOf(chordFromCase(unplayableC7, twoFingers)) == unplayableC7.expectedShape);
}

TEST_CASE("a power chord one hand can't play becomes the three string shape", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"C5", {kC2, kG2}, "x355xx"},
                                                              {"E5", {kE1, kB1, kE2}, "022xxx"},
                                                              {"F#5", {kFSharp1, kCSharp2}, "244xxx"},
                                                              {"A5", {kA4, kE6}, "x022xx"}}));
    INFO(playedCase.chordName);

    CHECK(shapeTextOf(chordFromCase(playedCase)) == playedCase.expectedShape);
}

TEST_CASE("a chord from a single played note keeps its note", "[progression-chord]")
{
    const auto played = chordFromPlayed(chordOf("E"), std::vector{kE4}, shippedCatalogue(), guitar::VoicingSetup{});

    CHECK(played.midiNotes == std::vector{kE4});
    CHECK_FALSE(played.shape.has_value());
}

TEST_CASE("a shapeless chord from played notes keeps them sorted", "[progression-chord]")
{
    guitar::VoicingSetup openStringsOnly;
    openStringsOnly.profile.highestFret = 0;

    const auto played =
        chordFromPlayed(chordOf("C#"), std::vector{kCSharp4, kF3, kGSharp3}, shippedCatalogue(), openStringsOnly);

    CHECK_FALSE(played.shape.has_value());
    CHECK(played.midiNotes == std::vector{kF3, kGSharp3, kCSharp4});
}

TEST_CASE("a shapeless chord with more notes than strings gets a block voicing", "[progression-chord]")
{
    guitar::VoicingSetup openStringsOnly;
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

progression::Chord dMajor()
{
    return {.midiNotes = {kD3, kA3, kD4, kFSharp4},
            .shape = guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 2}},
            .name = chordOf("D")};
}

guitar::Profile fretboard(const std::int32_t capo = 0, const std::int32_t lastFret = kNeckFrets)
{
    guitar::Profile profile;
    profile.capo = capo;
    profile.highestFret = lastFret;
    profile.maxSpan = kHandSpan;
    return profile;
}

std::optional<progression::Chord> clickedOnD(const FretPosition position)
{
    return editedAt(dMajor(), position, fretboard(), shippedCatalogue());
}

} // namespace

TEST_CASE("a saved shape that still plays the notes is the displayed shape", "[progression-chord]")
{
    CHECK(displayedShape(dMajor(), fretboard()) == *dMajor().shape);
}

TEST_CASE("a chord whose saved shape stopped fitting gets a placed shape", "[progression-chord]")
{
    CHECK(displayedShape(dMajor(), fretboard(kCapoTwo)) ==
          guitar::Shape{{guitar::kMutedString, 3, guitar::kMutedString, 0, 1, 0}});
}

TEST_CASE("a stored shape past the last fret gets a placed shape", "[progression-chord]")
{
    auto chord = dMajor();
    chord.shape = guitar::Shape{{10, 12, 12, 11, guitar::kMutedString, guitar::kMutedString}};
    constexpr std::int32_t kShortNeckFrets = 11;

    CHECK(displayedShape(chord, fretboard(0, kShortNeckFrets)) == *dMajor().shape);
}

TEST_CASE("a chord with a note below the strings has no displayed shape", "[progression-chord]")
{
    CHECK(displayedShape({.midiNotes = {kD2, kA3}}, fretboard()) ==
          std::unexpected(
              guitar::NoPlacement{.problem = guitar::PlacementProblem::TooLow, .outOfRangeNote = kD2, .conflict = {}}));
}

TEST_CASE("adding a note on a silent string", "[progression-chord]")
{
    const auto edited = clickedOnD({.string = kAString, .fret = 2});

    REQUIRE(edited.has_value());
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, 2, 0, 2, 3, 2}});
    CHECK(edited->midiNotes == std::vector{kB2, kD3, kA3, kD4, kFSharp4});
    CHECK_FALSE(edited->name.has_value());
}

TEST_CASE("clicking another fret moves the string's note", "[progression-chord]")
{
    const auto edited = clickedOnD({.string = kHighEString, .fret = 3});

    REQUIRE(edited.has_value());
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 3}});
    CHECK(edited->midiNotes == std::vector{kD3, kA3, kD4, kG4});
}

TEST_CASE("clicking a played note removes it", "[progression-chord]")
{
    const auto edited = clickedOnD({.string = kHighEString, .fret = 2});

    REQUIRE(edited.has_value());
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, guitar::kMutedString}});
    CHECK(edited->midiNotes == std::vector{kD3, kA3, kD4});
}

TEST_CASE("a name that still fits the notes is kept", "[progression-chord]")
{
    const auto edited = clickedOnD({.string = kAString, .fret = 5});

    REQUIRE(edited.has_value());
    CHECK(edited->midiNotes == std::vector{kD3, kD3, kA3, kD4, kFSharp4});
    CHECK(edited->name == chordOf("D"));
}

TEST_CASE("a rest becomes a one note chord", "[progression-chord]")
{
    const auto edited = editedAt(std::nullopt, {.string = kAString, .fret = 2}, fretboard(), shippedCatalogue());

    REQUIRE(edited.has_value());
    CHECK(edited->midiNotes == std::vector{kB2});
    CHECK(edited->shape == guitar::Shape{{guitar::kMutedString, 2, guitar::kMutedString, guitar::kMutedString,
                                          guitar::kMutedString, guitar::kMutedString}});
    CHECK_FALSE(edited->name.has_value());
}

TEST_CASE("removing the last note makes a rest", "[progression-chord]")
{
    const progression::Chord single{
        .midiNotes = {kB2},
        .shape = guitar::Shape{{guitar::kMutedString, 2, guitar::kMutedString, guitar::kMutedString,
                                guitar::kMutedString, guitar::kMutedString}}};

    CHECK_FALSE(editedAt(single, {.string = kAString, .fret = 2}, fretboard(), shippedCatalogue()).has_value());
}

TEST_CASE("a chord with no displayed shape is not edited", "[progression-chord]")
{
    const progression::Chord belowTheStrings{.midiNotes = {kD2, kA3}};

    CHECK(editedAt(belowTheStrings, {.string = kAString, .fret = 2}, fretboard(), shippedCatalogue()) ==
          belowTheStrings);
}
