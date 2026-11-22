// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/guitar/FretboardNotes.h"

#include "GuitarTestData.h"
#include "MidiPitches.h"
#include "TestCatalogueJson.h"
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

std::optional<theory::Scale> gMinor()
{
    return theory::Scale(theory::Note(theory::Letter::G, theory::kNatural),
                         *testdata::testCatalogue().scale("aeolian"));
}

theory::DisplayOptions spelledWith(const theory::SpellingPolicy spelling)
{
    return {.accidentals = theory::Accidentals::Unicode, .spelling = spelling};
}

} // namespace

TEST_CASE("the scale root and scale notes get their own roles", "[fretboard-notes]")
{
    CHECK(noteRole(7, gMinor()) == NoteRole::Root);
    CHECK(noteRole(10, gMinor()) == NoteRole::InScale);
    CHECK(noteRole(11, gMinor()) == NoteRole::Outside);
}

TEST_CASE("with no scale every note is plain", "[fretboard-notes]")
{
    CHECK(noteRole(7, std::nullopt) == NoteRole::Plain);
}

TEST_CASE("labels take the scale spelling", "[fretboard-notes]")
{
    CHECK(noteLabel(10, gMinor(), spelledWith(theory::SpellingPolicy::ScaleAware)) == "B♭");
    CHECK(noteLabel(3, gMinor(), spelledWith(theory::SpellingPolicy::ScaleAware)) == "E♭");
}

TEST_CASE("labels follow the sharps setting", "[fretboard-notes]")
{
    CHECK(noteLabel(10, std::nullopt, spelledWith(theory::SpellingPolicy::Sharps)) == "A♯");
}

TEST_CASE("hints name the note string and fret", "[fretboard-notes]")
{
    CHECK(noteHint(guitar::standardTuning(), 0, 3, 43, std::nullopt, spelledWith(theory::SpellingPolicy::ScaleAware)) ==
          "G2, low E string, fret 3");
}

TEST_CASE("hints call the thinnest e the high E string", "[fretboard-notes]")
{
    CHECK(noteHint(guitar::standardTuning(), 5, 0, 64, std::nullopt, spelledWith(theory::SpellingPolicy::ScaleAware)) ==
          "E4, high E string, open");
}

TEST_CASE("hints name strings with a unique letter plainly", "[fretboard-notes]")
{
    CHECK(noteHint(guitar::standardTuning(), 4, 0, 59, std::nullopt, spelledWith(theory::SpellingPolicy::ScaleAware)) ==
          "B3, B string, open");
}

TEST_CASE("hints call the middle of three same-letter strings the middle string", "[fretboard-notes]")
{
    const auto* openD = testdata::shippedTunings().find("open-d");
    REQUIRE(openD != nullptr);
    CHECK(noteHint(*openD, 2, 0, 50, std::nullopt, spelledWith(theory::SpellingPolicy::ScaleAware)) ==
          "D3, middle D string, open");
}

TEST_CASE("hints number a string when four strings share its letter", "[fretboard-notes]")
{
    const auto tuning = guitar::parseTuning("C2 C3 G3 C4 E4 C5");
    REQUIRE(tuning.has_value());
    CHECK(noteHint(*tuning, 3, 0, 60, std::nullopt, spelledWith(theory::SpellingPolicy::ScaleAware)) ==
          "C4, string 3 (C), open");
}

namespace
{

constexpr std::string_view kNoteText = "B2, A string, fret 2";
constexpr std::string_view kCtrlClick = "Ctrl+click";

SelectedChord dMajor()
{
    return {.midiNotes = {kD3, kA3, kD4, kFSharp4},
            .played = guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 2}},
            .problem = std::nullopt};
}

SelectedChord unplaceable(guitar::NoPlacement problem)
{
    return {.midiNotes = {kD3}, .played = std::nullopt, .problem = std::move(problem)};
}

SelectedChord unplaceable(const guitar::PlacementProblem problem, const std::int32_t midi)
{
    return unplaceable({.problem = problem, .midi = midi, .clash = {}});
}

SelectedChord clashing(std::vector<std::int32_t> notes, std::vector<std::int32_t> strings)
{
    return unplaceable({.problem = guitar::PlacementProblem::SameString,
                        .midi = 0,
                        .clash = {.notes = std::move(notes), .strings = std::move(strings)}});
}

std::string hintFor(const SelectedChord& selected, const FretClick& click)
{
    return editHint(selected, click, kNoteText, kCtrlClick, guitar::standardTuning(), std::nullopt,
                    spelledWith(theory::SpellingPolicy::ScaleAware));
}

constexpr FretClick kFreeString{.string = 1, .fret = 2, .midi = kB2};

} // namespace

TEST_CASE("the played shape gets the bright fill", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), 2, 0, kD3, std::nullopt) == CellFill::Played);
}

TEST_CASE("the same pitch elsewhere gets the chord fill", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), 1, 5, kD3, std::nullopt) == CellFill::ChordPitch);
}

TEST_CASE("another octave of a chord note gets no fill", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), 5, 10, kD5, std::nullopt) == CellFill::None);
}

TEST_CASE("both places of a unison are filled", "[fretboard-notes]")
{
    const SelectedChord unison{.midiNotes = {kB3, kB3},
                               .played = guitar::Shape{{guitar::kMutedString, guitar::kMutedString,
                                                        guitar::kMutedString, 4, 0, guitar::kMutedString}},
                               .problem = std::nullopt};
    CHECK(cellFill(unison, 3, 4, kB3, std::nullopt) == CellFill::Played);
    CHECK(cellFill(unison, 4, 0, kB3, std::nullopt) == CellFill::Played);
    CHECK(cellFill(unison, 2, 9, kB3, std::nullopt) == CellFill::ChordPitch);
}

TEST_CASE("the hovered pitch is grey everywhere", "[fretboard-notes]")
{
    CHECK(cellFill(std::nullopt, 3, 3, kBFlat3, kBFlat3) == CellFill::Hovered);
}

TEST_CASE("hover covers chord pitches but not the played shape", "[fretboard-notes]")
{
    CHECK(cellFill(dMajor(), 1, 5, kD3, kD3) == CellFill::Hovered);
    CHECK(cellFill(dMajor(), 2, 0, kD3, kD3) == CellFill::Played);
}

TEST_CASE("clicking the shape removes and a free string adds", "[fretboard-notes]")
{
    CHECK(fretEditAt(dMajor(), 2, 0) == FretEdit::Remove);
    CHECK(fretEditAt(dMajor(), 1, 2) == FretEdit::Add);
}

TEST_CASE("clicking another fret on a played string moves its note", "[fretboard-notes]")
{
    CHECK(fretEditAt(dMajor(), 5, 3) == FretEdit::Move);
}

TEST_CASE("a rest takes notes and a chord with no shape takes none", "[fretboard-notes]")
{
    CHECK(fretEditAt(SelectedChord{}, 1, 2) == FretEdit::Add);
    CHECK(fretEditAt(unplaceable(guitar::PlacementProblem::TooLow, kD2), 1, 2) == FretEdit::None);
    CHECK(fretEditAt(std::nullopt, 1, 2) == FretEdit::None);
}

TEST_CASE("edit hints say what the click does to the chord", "[fretboard-notes]")
{
    CHECK(hintFor(dMajor(), kFreeString) == "B2, A string, fret 2. Ctrl+click to add it to the chord.");
    CHECK(hintFor(dMajor(), {.string = 2, .fret = 0, .midi = kD3}) ==
          "B2, A string, fret 2. Ctrl+click to take it out of the chord.");
    CHECK(hintFor(SelectedChord{}, kFreeString) == "B2, A string, fret 2. Ctrl+click to start a chord with it.");
}

TEST_CASE("a move hint names the note it replaces", "[fretboard-notes]")
{
    CHECK(hintFor(dMajor(), {.string = 5, .fret = 3, .midi = kG4}) ==
          "B2, A string, fret 2. Ctrl+click to play G instead of F♯ in the chord.");
}

TEST_CASE("a move to another octave names both octaves", "[fretboard-notes]")
{
    CHECK(hintFor(dMajor(), {.string = 5, .fret = 14, .midi = kFSharp5}) ==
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

namespace
{

constexpr std::int32_t kLowEString = 0;
constexpr std::int32_t kAString = 1;

} // namespace

TEST_CASE("a same-string hint names the notes and their string", "[fretboard-notes]")
{
    CHECK(hintFor(clashing({kE2, kF2}, {kLowEString}), kFreeString) ==
          "B2, A string, fret 2. E2 and F2 can only be played on the low E string, so this chord can't be changed "
          "here.");
}

TEST_CASE("a same-string hint counts a unison", "[fretboard-notes]")
{
    CHECK(hintFor(clashing({kE2, kE2}, {kLowEString}), kFreeString) ==
          "B2, A string, fret 2. Two E2 notes can only be played on the low E string, so this chord can't be "
          "changed here.");
}

TEST_CASE("a same-string hint counts the strings when there are several", "[fretboard-notes]")
{
    CHECK(hintFor(clashing({kB2, kC3, kCSharp3}, {kLowEString, kAString}), kFreeString) ==
          "B2, A string, fret 2. B2, C3 and C♯3 can only be played on two strings, so this chord can't be changed "
          "here.");
}

TEST_CASE("a note no string reaches says so", "[fretboard-notes]")
{
    CHECK(hintFor(clashing({kGSharp2}, {}), kFreeString) ==
          "B2, A string, fret 2. A♭2 can't be played on any string, so this chord can't be changed here.");
}

TEST_CASE("with nothing to edit the hint is the note", "[fretboard-notes]")
{
    const SelectedChord unplacedWithoutReason{.midiNotes = {kD3}, .played = std::nullopt, .problem = std::nullopt};
    CHECK(hintFor(unplacedWithoutReason, kFreeString) == kNoteText);
}
