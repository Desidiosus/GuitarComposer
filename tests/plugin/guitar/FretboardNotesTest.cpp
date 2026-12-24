// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/guitar/FretboardNotes.h"

#include "GuitarTestData.h"
#include "MidiPitches.h"
#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

constexpr std::int32_t kPitchClassEFlat = 3;
constexpr std::int32_t kPitchClassG = 7;
constexpr std::int32_t kPitchClassBFlat = 10;
constexpr std::int32_t kPitchClassB = 11;
constexpr std::int32_t kLowEString = 0;
constexpr std::int32_t kAString = 1;
constexpr std::int32_t kDString = 2;
constexpr std::int32_t kGString = 3;
constexpr std::int32_t kBString = 4;
constexpr std::int32_t kHighEString = 5;
constexpr std::int32_t kOpenFret = 0;
constexpr std::int32_t kMiddleCOctave = 4;

std::optional<theory::Scale> gMinor()
{
    return theory::Scale(theory::Note(theory::Letter::G, theory::kNatural),
                         *testdata::testCatalogue().scale("aeolian"));
}

theory::Scale aMinor()
{
    return key(theory::Letter::A, theory::kNatural, "aeolian");
}

theory::Scale eMajor()
{
    return key(theory::Letter::E, theory::kNatural, "major");
}

theory::Scale cSharpMajor()
{
    return key(theory::Letter::C, theory::kSharp, "major");
}

constexpr theory::DisplayOptions kUnicode{.accidentals = theory::Accidentals::Unicode};

} // namespace

TEST_CASE("the scale root and scale notes get their own roles", "[fretboard-notes]")
{
    CHECK(noteRole(kPitchClassG, gMinor()) == NoteRole::Root);
    CHECK(noteRole(kPitchClassBFlat, gMinor()) == NoteRole::InScale);
    CHECK(noteRole(kPitchClassB, gMinor()) == NoteRole::Outside);
}

TEST_CASE("with no scale every note is plain", "[fretboard-notes]")
{
    CHECK(noteRole(kPitchClassG, std::nullopt) == NoteRole::Plain);
}

TEST_CASE("labels take the scale spelling", "[fretboard-notes]")
{
    CHECK(noteLabel(kPitchClassBFlat, gMinor(), kUnicode) == "B♭");
    CHECK(noteLabel(kPitchClassEFlat, gMinor(), kUnicode) == "E♭");
}

TEST_CASE("middle C on the neck is marked C4", "[fretboard-notes]")
{
    CHECK(octaveNumber(theory::kMiddleC, aMinor()) == kMiddleCOctave);
}

TEST_CASE("every C on the neck is marked with its own octave", "[fretboard-notes]")
{
    constexpr std::int32_t kLowEFretOfC3 = 8;
    constexpr std::int32_t kOctaveOfC3 = 3;
    constexpr std::int32_t kOctaveOfC5 = 5;
    const auto lowE = guitar::standardTuning().openMidi(kLowEString);
    CHECK(octaveNumber(lowE + kLowEFretOfC3, aMinor()) == kOctaveOfC3);
    CHECK(octaveNumber(kC5, aMinor()) == kOctaveOfC5);
}

TEST_CASE("notes other than C have no octave number", "[fretboard-notes]")
{
    CHECK_FALSE(octaveNumber(kB3, aMinor()));
    CHECK_FALSE(octaveNumber(kCSharp4, aMinor()));
    CHECK_FALSE(octaveNumber(kA3, aMinor()));
}

TEST_CASE("without a scale every C is marked", "[fretboard-notes]")
{
    CHECK(octaveNumber(theory::kMiddleC, std::nullopt) == kMiddleCOctave);
}

TEST_CASE("a C outside the scale is marked too", "[fretboard-notes]")
{
    CHECK(octaveNumber(theory::kMiddleC, eMajor()) == kMiddleCOctave);
}

TEST_CASE("a scale that calls C a B sharp has no octave numbers", "[fretboard-notes]")
{
    CHECK_FALSE(octaveNumber(theory::kMiddleC, cSharpMajor()));
    CHECK_FALSE(octaveNumber(kC5, cSharpMajor()));
}

TEST_CASE("hints name the note string and fret", "[fretboard-notes]")
{
    CHECK(noteHint(guitar::standardTuning(), kLowEString, 3, kG2, std::nullopt, kUnicode) ==
          "G2, low E string, fret 3");
}

TEST_CASE("hints call the thinnest e the high E string", "[fretboard-notes]")
{
    CHECK(noteHint(guitar::standardTuning(), kHighEString, kOpenFret, kE4, std::nullopt, kUnicode) ==
          "E4, high E string, open");
}

TEST_CASE("hints name strings with a unique letter plainly", "[fretboard-notes]")
{
    CHECK(noteHint(guitar::standardTuning(), kBString, kOpenFret, kB3, std::nullopt, kUnicode) == "B3, B string, open");
}

TEST_CASE("hints call the middle of three same-letter strings the middle string", "[fretboard-notes]")
{
    const auto* openD = testdata::shippedTunings().find("open-d");
    REQUIRE(openD != nullptr);
    CHECK(noteHint(*openD, kDString, kOpenFret, kD3, std::nullopt, kUnicode) == "D3, middle D string, open");
}

TEST_CASE("hints number a string when four strings share its letter", "[fretboard-notes]")
{
    const auto tuning = guitar::parseTuning("C2 C3 G3 C4 E4 C5");
    REQUIRE(tuning.has_value());
    CHECK(noteHint(*tuning, 3, kOpenFret, kC4, std::nullopt, kUnicode) == "C4, string 3 (C), open");
}

namespace
{

constexpr std::string_view kNoteText = "B2, A string, fret 2";
constexpr std::string_view kCtrlClick = "Ctrl+click";

FretboardChord dMajor()
{
    return {.midiNotes = {kD3, kA3, kD4, kFSharp4},
            .shape = guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 2}},
            .problem = std::nullopt};
}

FretboardChord unplaceable(guitar::NoPlacement problem)
{
    return {.midiNotes = {kD3}, .shape = std::nullopt, .problem = std::move(problem)};
}

FretboardChord unplaceable(const guitar::PlacementProblem problem, const std::int32_t midi)
{
    return unplaceable({.problem = problem, .outOfRangeNote = midi, .conflict = {}});
}

FretboardChord conflicting(std::vector<std::int32_t> notes, std::vector<std::int32_t> strings)
{
    return unplaceable({.problem = guitar::PlacementProblem::SameString,
                        .outOfRangeNote = 0,
                        .conflict = {.notes = std::move(notes), .strings = std::move(strings)}});
}

std::string hintFor(const FretboardChord& chord, const FretClick& click)
{
    return editHint(chord, click, kNoteText, kCtrlClick, guitar::standardTuning(), std::nullopt, kUnicode);
}

constexpr FretClick kFreeString{.string = kAString, .fret = 2, .midi = kB2};

} // namespace

TEST_CASE("the played shape gets the bright fill", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), kDString, kOpenFret, kD3, std::nullopt) == CellFill::Played);
}

TEST_CASE("the same pitch elsewhere gets the chord fill", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), kAString, 5, kD3, std::nullopt) == CellFill::ChordPitch);
}

TEST_CASE("another octave of a chord note gets no fill", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), kHighEString, 10, kD5, std::nullopt) == CellFill::None);
}

TEST_CASE("both places of a unison are filled", "[fretboard-notes]")
{
    const FretboardChord unison{.midiNotes = {kB3, kB3},
                                .shape = guitar::Shape{{guitar::kMutedString, guitar::kMutedString,
                                                        guitar::kMutedString, 4, 0, guitar::kMutedString}},
                                .problem = std::nullopt};
    CHECK(cellFill(unison, kGString, 4, kB3, std::nullopt) == CellFill::Played);
    CHECK(cellFill(unison, kBString, kOpenFret, kB3, std::nullopt) == CellFill::Played);
    CHECK(cellFill(unison, kDString, 9, kB3, std::nullopt) == CellFill::ChordPitch);
}

TEST_CASE("the hovered pitch is grey everywhere", "[fretboard-notes]")
{
    CHECK(cellFill(std::nullopt, kGString, 3, kBFlat3, kBFlat3) == CellFill::Hovered);
}

TEST_CASE("hover covers chord pitches but not the played shape", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), kAString, 5, kD3, kD3) == CellFill::Hovered);
    CHECK(cellFill(dMajor(), kDString, kOpenFret, kD3, kD3) == CellFill::Played);
}

TEST_CASE("clicking the shape removes and a free string adds", "[fretboard-notes]")
{
    CHECK(fretEditAt(dMajor(), kDString, kOpenFret) == FretEdit::Remove);
    CHECK(fretEditAt(dMajor(), kFreeString.string, kFreeString.fret) == FretEdit::Add);
}

TEST_CASE("clicking another fret on a played string moves its note", "[fretboard-notes]")
{
    CHECK(fretEditAt(dMajor(), kHighEString, 3) == FretEdit::Move);
}

TEST_CASE("a rest takes notes and a chord with no shape takes none", "[fretboard-notes]")
{
    CHECK(fretEditAt(FretboardChord{}, kFreeString.string, kFreeString.fret) == FretEdit::Add);
    CHECK(fretEditAt(unplaceable(guitar::PlacementProblem::TooLow, kD2), kFreeString.string, kFreeString.fret) ==
          FretEdit::None);
    CHECK(fretEditAt(std::nullopt, kFreeString.string, kFreeString.fret) == FretEdit::None);
}

TEST_CASE("edit hints say what the click does to the chord", "[fretboard-notes]")
{
    CHECK(hintFor(dMajor(), kFreeString) == "B2, A string, fret 2. Ctrl+click to add it to the chord.");
    CHECK(hintFor(dMajor(), {.string = kDString, .fret = kOpenFret, .midi = kD3}) ==
          "B2, A string, fret 2. Ctrl+click to remove it from the chord.");
    CHECK(hintFor(FretboardChord{}, kFreeString) == "B2, A string, fret 2. Ctrl+click to start a chord with it.");
}

TEST_CASE("a move hint names the note it replaces", "[fretboard-notes]")
{
    CHECK(hintFor(dMajor(), {.string = kHighEString, .fret = 3, .midi = kG4}) ==
          "B2, A string, fret 2. Ctrl+click to play G instead of F♯ in the chord.");
}

TEST_CASE("a move to another octave names both octaves", "[fretboard-notes]")
{
    CHECK(hintFor(dMajor(), {.string = kHighEString, .fret = 14, .midi = kFSharp5}) ==
          "B2, A string, fret 2. Ctrl+click to play F♯5 instead of F♯4 in the chord.");
}

TEST_CASE("a chord that can't be placed says why", "[fretboard-notes]")
{
    using enum guitar::PlacementProblem;
    CHECK(hintFor(unplaceable(TooLow, kD2), kFreeString) ==
          "B2, A string, fret 2. D2 is lower than the lowest string, so this chord can't be changed here.");
    CHECK(hintFor(unplaceable(TooHigh, kE6), kFreeString) ==
          "B2, A string, fret 2. E6 is higher than the last fret, so this chord can't be changed here.");
    CHECK(hintFor(unplaceable(TooManyNotes, 0), kFreeString) ==
          "B2, A string, fret 2. This chord has more notes than the guitar has strings, so it can't be changed here.");
}

TEST_CASE("a same-string hint names the notes and their string", "[fretboard-notes]")
{
    CHECK(hintFor(conflicting({kE2, kF2}, {kLowEString}), kFreeString) ==
          "B2, A string, fret 2. E2 and F2 can only be played on the low E string, so this chord can't be changed "
          "here.");
}

TEST_CASE("a same-string hint counts a unison", "[fretboard-notes]")
{
    CHECK(hintFor(conflicting({kE2, kE2}, {kLowEString}), kFreeString) ==
          "B2, A string, fret 2. Two E2 notes can only be played on the low E string, so this chord can't be "
          "changed here.");
}

TEST_CASE("a same-string hint counts the strings when there are several", "[fretboard-notes]")
{
    CHECK(hintFor(conflicting({kB2, kC3, kCSharp3}, {kLowEString, kAString}), kFreeString) ==
          "B2, A string, fret 2. B2, C3 and C♯3 can only be played on two strings, so this chord can't be changed "
          "here.");
}

TEST_CASE("a note no string can play says so", "[fretboard-notes]")
{
    CHECK(hintFor(conflicting({kGSharp2}, {}), kFreeString) ==
          "B2, A string, fret 2. A♭2 can't be played on any string, so this chord can't be changed here.");
}

TEST_CASE("with nothing to edit the hint is the note", "[fretboard-notes]")
{
    const FretboardChord unplacedWithoutReason{.midiNotes = {kD3}, .shape = std::nullopt, .problem = std::nullopt};
    CHECK(hintFor(unplacedWithoutReason, kFreeString) == kNoteText);
}
