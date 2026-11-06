// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/FretboardNotes.h"

#include "GuitarTestData.h"
#include "TestCatalogueJson.h"
#include "engine/theory/Constants.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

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

std::vector<std::string> menuTuningIds()
{
    std::vector<std::string> ids;
    for (const auto* tuning : menuTunings(testdata::shippedTunings()))
    {
        ids.push_back(tuning->id);
    }
    return ids;
}

} // namespace

TEST_CASE("the scale root and scale notes get their own roles", "[fretboard-notes]")
{
    CHECK(noteRole(7, gMinor(), false) == NoteRole::Root);
    CHECK(noteRole(10, gMinor(), false) == NoteRole::InScale);
    CHECK(noteRole(11, gMinor(), false) == NoteRole::Outside);
}

TEST_CASE("with no scale every note is plain", "[fretboard-notes]")
{
    CHECK(noteRole(7, std::nullopt, false) == NoteRole::Plain);
}

TEST_CASE("chord notes outrank the scale", "[fretboard-notes]")
{
    CHECK(noteRole(11, gMinor(), true) == NoteRole::Chord);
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

TEST_CASE("the tuning menu lists six-string guitar tunings only", "[fretboard-notes]")
{
    const auto ids = menuTuningIds();
    REQUIRE_FALSE(ids.empty());
    CHECK(ids.front() == "standard");
    for (const auto* listed : {"drop-d", "baritone-b"})
    {
        CHECK(std::ranges::contains(ids, listed));
    }
    for (const auto* left : {"bass-6", "seven-string", "ukulele", "banjo"})
    {
        CHECK_FALSE(std::ranges::contains(ids, left));
    }
}
