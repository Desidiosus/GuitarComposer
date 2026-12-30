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
    const std::vector<std::vector<std::int32_t>> invalidNotes{{},
                                                              std::vector(kMaxChordNotes + 1, kC3),
                                                              {theory::kLowestMidiNote - 1},
                                                              {theory::kHighestMidiNote + 1},
                                                              {kE3, kC3}};
    for (const auto& notes : invalidNotes)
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

guitar::VoicingSetup openStringsSetup()
{
    auto setup = shippedSetup();
    setup.profile.highestFret = 0;
    return setup;
}

guitar::VoicingSetup easyShapesSetup()
{
    auto setup = shippedSetup();
    setup.profile.preferences.difficulties = guitar::DifficultySet::of({guitar::Difficulty::Easy});
    return setup;
}

progression::Chord chordFromCase(const PlayedNotesCase& playedCase, const guitar::VoicingSetup& setup = shippedSetup())
{
    return chordFromPlayed(chordOf(playedCase.chordName), playedCase.notes, shippedCatalogue(), setup);
}

progression::Chord guitarChordFromCase(const PlayedNotesCase& playedCase,
                                       const guitar::VoicingSetup& setup = shippedSetup())
{
    return guitarChordFromPlayed(chordOf(playedCase.chordName), playedCase.notes, shippedCatalogue(), setup);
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

TEST_CASE("an unplayable chord becomes the common shape that keeps the most notes", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"C", {kC2, kC4, kE4, kG4}, "x35553"},
                                                              {"C/E", {kE1, kC4, kE4, kG4}, "035553"},
                                                              {"Dm7", {kD3, kF3, kA3, kC4}, "xx0211"},
                                                              {"G7", {kG2, kB2, kD3, kF3}, "320001"},
                                                              {"D", {kD2, kFSharp3, kA3}, "xx0232"},
                                                              {"D/F#", {kFSharp2, kA3, kD5}, "xx4232"},
                                                              {"B7", {kB2, kDSharp3, kFSharp3, kA3}, "x21202"},
                                                              {"Fmaj7", {kF2, kA2, kC3, kE3}, "132211"},
                                                              {"C#7", {kCSharp2, kF4, kGSharp4, kB4}, "x46464"},
                                                              {"F#m7", {kFSharp3, kA3, kCSharp4, kE5}, "242222"}}));
    INFO(playedCase.chordName);

    const auto chord = chordFromCase(playedCase);

    CHECK(chord.name == chordOf(playedCase.chordName));
    CHECK(shapeTextOf(chord) == playedCase.expectedShape);
    CHECK(playableShape(chord, guitar::standardTuning(), 0) == chord.shape);
}

TEST_CASE("the best ranked shape wins when common shapes keep equally many notes", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"A", {kA2, kCSharp3, kE3, kE5}, "x02220"},
                                                              {"B", {kB2, kDSharp3, kFSharp3, kFSharp5}, "x24442"},
                                                              {"D", {kD3, kFSharp3, kA3, kFSharp5}, "xx0232"},
                                                              {"Gm", {kG2, kBFlat2, kD3, kG5}, "355333"},
                                                              {"C", {kC6, kE6, kG6}, "x32010"},
                                                              {"Cmaj7", {kC4, kE5, kG5, kB5}, "x32000"}}));
    INFO(playedCase.chordName);

    CHECK(shapeTextOf(chordFromCase(playedCase)) == playedCase.expectedShape);
}

TEST_CASE("an unplayable chord without a common shape gets the best shape", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"D9", {kD4, kFSharp4, kC5, kE5}, "x54555"},
                                                              {"Dm7b5", {kD3, kF3, kGSharp3, kC5}, "xx0111"},
                                                              {"Adim", {kA3, kC5, kDSharp5}, "x0121x"},
                                                              {"Dadd9/F#", {kFSharp2, kD4, kA4, kE5}, "200230"}}));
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

TEST_CASE("without a common shape the best shape with the bass of the chord goes first", "[progression-chord]")
{
    const PlayedNotesCase unplayableC7{"C7", {kC2, kE4, kG4, kBFlat4}, "8780xx"};

    CHECK(shapeTextOf(chordFromCase(unplayableC7, easyShapesSetup())) == unplayableC7.expectedShape);
}

TEST_CASE("the best shape may have another bass note when none has the bass of the chord", "[progression-chord]")
{
    const PlayedNotesCase unplayableF{"F", {kF2, kA2, kC3}, "x0321x"};

    CHECK(shapeTextOf(chordFromCase(unplayableF, easyShapesSetup())) == unplayableF.expectedShape);
}

TEST_CASE("the best shape may have a muted inner string when no full shape fits", "[progression-chord]")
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

TEST_CASE("a played triad or sus chord becomes the nearest common shape", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"Am", {kA3, kC4, kE4}, "x02210"},
                                                              {"Dm", {kD4, kF4, kA4}, "x57765"},
                                                              {"Em", {kE4, kG4, kB4}, "x79987"},
                                                              {"A", {kA2, kCSharp3, kE3}, "x02220"},
                                                              {"C", {kC3, kE3, kG3}, "x32010"},
                                                              {"C", {kC4, kE4, kG4}, "x35553"},
                                                              {"C", {kC5, kE5, kG5}, "8-10-10-9-8-8"},
                                                              {"G", {kG2, kB2, kD3}, "320033"},
                                                              {"G", {kG3, kB3, kD4}, "355433"},
                                                              {"Dsus4", {kD3, kG3, kA3}, "xx0233"},
                                                              {"Asus4", {kA2, kD3, kE3}, "x02230"},
                                                              {"Esus4", {kE2, kA2, kB2}, "022200"},
                                                              {"Bbsus4", {kBFlat3, kDSharp4, kF4}, "688866"},
                                                              {"Bdim", {kB3, kD4, kF4}, "x2343x"},
                                                              {"Edim", {kE2, kG2, kBFlat2}, "x7898x"}}));
    INFO(playedCase.chordName);

    const auto chord = guitarChordFromCase(playedCase);

    CHECK(chord.name == chordOf(playedCase.chordName));
    CHECK(shapeTextOf(chord) == playedCase.expectedShape);
}

TEST_CASE("a played inversion becomes a common shape that keeps the played bass note", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"C/G", {kG3, kC4, kE4}, "332010"},
                                                              {"C/E", {kE3, kG3, kC4}, "xx2010"},
                                                              {"Am/C", {kC4, kE4, kA4}, "877555"},
                                                              {"Dm/A", {kA3, kD4, kF4}, "x00231"},
                                                              {"Cm/Eb", {kDSharp3, kG3, kC4}, "x6554x"},
                                                              {"F/A", {kA2, kC3, kF3}, "x03211"},
                                                              {"E/B", {kB3, kE4, kGSharp4}, "xx9997"}}));
    INFO(playedCase.chordName);

    const auto chord = guitarChordFromCase(playedCase);

    CHECK(chord.name == chordOf(playedCase.chordName));
    CHECK(shapeTextOf(chord) == playedCase.expectedShape);
}

TEST_CASE("a played triad without a common shape becomes the best ranked full shape", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>(
        {{"Adim/Eb", {kDSharp3, kA3, kC4}, "x6754x"}, {"Gdim/Bb", {kBFlat3, kCSharp4, kG4}, "xx8686"}}));
    INFO(playedCase.chordName);

    CHECK(shapeTextOf(guitarChordFromCase(playedCase)) == playedCase.expectedShape);
}

TEST_CASE("a played triad gets at least four strings when partial shapes are allowed", "[progression-chord]")
{
    const PlayedNotesCase partialC{"C/G", {kG3, kC4, kE4}, "332010"};
    auto setup = shippedSetup();
    setup.profile.preferences.partialShapes = true;

    CHECK(shapeTextOf(guitarChordFromCase(partialC, setup)) == partialC.expectedShape);
}

TEST_CASE("playable chords other than three-note triads or sus chords stay as played", "[progression-chord]")
{
    const auto playedCase = GENERATE(values<PlayedNotesCase>({{"G5", {kG2, kD3, kG3}, "355xxx"},
                                                              {"A5", {kA2, kE3, kE4}, "x02xx0"},
                                                              {"Am", {kA3, kC4, kE4, kA4}, "xx7555"},
                                                              {"C", {kG3, kC4, kE4, kG4}, "xx5553"},
                                                              {"Am7no5", {kA2, kG3, kC4}, "x055xx"},
                                                              {"C7no3", {kC3, kG3, kBFlat3}, "x353xx"},
                                                              {"Cno5", {kC3, kE3}, "x32xxx"}}));
    INFO(playedCase.chordName);

    const auto chord = guitarChordFromCase(playedCase);

    CHECK(chord.midiNotes == playedCase.notes);
    CHECK(shapeTextOf(chord) == playedCase.expectedShape);
}

TEST_CASE("a playable triad stays as played when no full shape exists", "[progression-chord]")
{
    const PlayedNotesCase openEm{"Em", {kG3, kB3, kE4}, "xxx000"};

    CHECK(shapeTextOf(guitarChordFromCase(openEm, openStringsSetup())) == openEm.expectedShape);
}

TEST_CASE("a playable triad stays as played when every full shape has another bass note", "[progression-chord]")
{
    const PlayedNotesCase partialF{"F", {kF3, kA3, kC4}, "xx321x"};

    CHECK(shapeTextOf(guitarChordFromCase(partialF, easyShapesSetup())) == partialF.expectedShape);
}

TEST_CASE("a chord from a single played note keeps its note", "[progression-chord]")
{
    const auto played = chordFromPlayed(chordOf("E"), std::vector{kE4}, shippedCatalogue(), guitar::VoicingSetup{});

    CHECK(played.midiNotes == std::vector{kE4});
    CHECK_FALSE(played.shape.has_value());
}

TEST_CASE("a shapeless chord from played notes keeps them sorted", "[progression-chord]")
{
    const auto played =
        chordFromPlayed(chordOf("C#"), std::vector{kCSharp4, kF3, kGSharp3}, shippedCatalogue(), openStringsSetup());

    CHECK_FALSE(played.shape.has_value());
    CHECK(played.midiNotes == std::vector{kF3, kGSharp3, kCSharp4});
}

TEST_CASE("a shapeless chord with more notes than strings gets a block voicing", "[progression-chord]")
{
    const std::vector<std::int32_t> cluster{37, 41, 44, 49, 53, 56, 61, 65, 68, 73};
    auto plainNotes = guitar::blockVoicing(chordOf("C#"));
    std::ranges::sort(plainNotes);

    const auto played = chordFromPlayed(chordOf("C#"), cluster, shippedCatalogue(), openStringsSetup());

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

namespace
{

const guitar::Shape kOpenC{{guitar::kMutedString, 3, 2, 0, 1, 0}};
const guitar::Shape kOpenCOverE{{0, 3, 2, 0, 1, 0}};
const guitar::Shape kOpenCOverD{{guitar::kMutedString, guitar::kMutedString, 0, 0, 1, 0}};

} // namespace

TEST_CASE("a chosen shape plays its notes under the chord's name", "[progression-chord]")
{
    const auto chosen = withShape(chordOf("C"), kOpenC, fretboard());

    CHECK(chosen.midiNotes == std::vector{kC3, kE3, kG3, kC4, kE4});
    CHECK(chosen.shape == kOpenC);
    CHECK(chosen.name == chordOf("C"));
}

TEST_CASE("a chosen shape sounds above the capo", "[progression-chord]")
{
    const auto chosen = withShape(chordOf("C"), kOpenC, fretboard(kCapoTwo));

    CHECK(chosen.midiNotes == std::vector{kD3, kFSharp3, kA3, kD4, kFSharp4});
}

TEST_CASE("a chosen shape lists its notes from low to high", "[progression-chord]")
{
    const guitar::Shape bassOnTheDString{{guitar::kMutedString, 10, 2, 0, 1, 0}};

    CHECK(withShape(chordOf("C"), bassOnTheDString, fretboard()).midiNotes == std::vector{kE3, kG3, kG3, kC4, kE4});
}

TEST_CASE("a chosen shape with another chord note in the bass gets a slash", "[progression-chord]")
{
    CHECK(withShape(chordOf("C"), kOpenCOverE, fretboard()).name == chordOf("C/E"));
    CHECK(withShape(chordOf("C/G"), kOpenCOverE, fretboard()).name == chordOf("C/E"));
}

TEST_CASE("a chosen shape names its bass without a double accidental", "[progression-chord]")
{
    const guitar::Shape dSharpOverG{{3, 6, 5, 3, 4, 3}};

    CHECK(withShape(chordOf("D#"), dSharpOverG, fretboard()).name == chordOf("D#/G"));
}

TEST_CASE("a chosen shape with the root in the bass drops the slash", "[progression-chord]")
{
    CHECK(withShape(chordOf("C/E"), kOpenC, fretboard()).name == chordOf("C"));
}

TEST_CASE("a chosen shape keeps a bass from outside the chord", "[progression-chord]")
{
    const guitar::Shape abOverGb{{2, 3, 1, 1, 1, guitar::kMutedString}};

    CHECK(withShape(chordOf("C/D"), kOpenCOverD, fretboard()).name == chordOf("C/D"));
    CHECK(withShape(chordOf("Ab/Gb"), abOverGb, fretboard()).name == chordOf("Ab/Gb"));
}
