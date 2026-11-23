// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChips.h"

#include "GuitarTestData.h"
#include "TestHelpers.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "plugin/sketch/ScaleColour.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <ranges>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

std::vector<std::string> namesOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::name) | std::ranges::to<std::vector>();
}

std::vector<std::string> numeralsOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform([](const ScaleChip& chip) { return chip.numeral.text(); }) |
           std::ranges::to<std::vector>();
}

std::vector<theory::Chord> chordsOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::chord) | std::ranges::to<std::vector>();
}

std::vector<ScaleFit> fitsOf(const std::vector<ScaleChip>& chips)
{
    return chips | std::views::transform(&ScaleChip::fit) | std::ranges::to<std::vector>();
}

std::vector<std::string> namesOfChords(const std::initializer_list<std::string_view> symbols)
{
    return symbols | std::views::transform([](const std::string_view symbol) { return nameOf(chordOf(symbol)); }) |
           std::ranges::to<std::vector>();
}

theory::Scale cMajor()
{
    return key(theory::Letter::C, 0, "major");
}

} // namespace

TEST_CASE("E minor's chips are its triads with numerals", "[scale-chips]")
{
    const auto chips = scaleChips(key(theory::Letter::E, 0, "aeolian"), ScaleColour::Triads, shippedCatalogue(), {});

    CHECK(namesOf(chips) == std::vector<std::string>{nameOf(chordOf("Em")), nameOf(chordOf("F#dim")),
                                                     nameOf(chordOf("G")), nameOf(chordOf("Am")), nameOf(chordOf("Bm")),
                                                     nameOf(chordOf("C")), nameOf(chordOf("D"))});
    CHECK(numeralsOf(chips) == std::vector<std::string>{"i", "ii°", "III", "iv", "v", "VI", "VII"});
    CHECK(chips[1].chord == chordOf("F#dim"));
}

TEST_CASE("A minor pentatonic gets the chips of A minor", "[scale-chips]")
{
    const auto chips =
        scaleChips(key(theory::Letter::A, 0, "minor-pentatonic"), ScaleColour::Triads, shippedCatalogue(), {});

    CHECK(chordsOf(chips) ==
          chordsOf(scaleChips(key(theory::Letter::A, 0, "aeolian"), ScaleColour::Triads, shippedCatalogue(), {})));
    CHECK(numeralsOf(chips) == std::vector<std::string>{"i", "ii°", "III", "iv", "v", "VI", "VII"});
}

TEST_CASE("C major pentatonic gets the chips of C major", "[scale-chips]")
{
    const auto chips =
        scaleChips(key(theory::Letter::C, 0, "major-pentatonic"), ScaleColour::Triads, shippedCatalogue(), {});

    CHECK(chordsOf(chips) == chordsOf(scaleChips(cMajor(), ScaleColour::Triads, shippedCatalogue(), {})));
}

TEST_CASE("C major's 7ths chips", "[scale-chips]")
{
    const auto chips = scaleChips(cMajor(), ScaleColour::Sevenths, shippedCatalogue(), {});

    CHECK(namesOf(chips) == namesOfChords({"Cmaj7", "Dm7", "Em7", "Fmaj7", "G7", "Am7", "Bm7b5"}));
    CHECK(numeralsOf(chips) == std::vector<std::string>{"Imaj7", "ii7", "iii7", "IVmaj7", "V7", "vi7", "viiø7"});
}

TEST_CASE("sus chips sit on every degree even outside the scale", "[scale-chips]")
{
    const auto sus2 = scaleChips(cMajor(), ScaleColour::Sus2, shippedCatalogue(), {});
    const auto sus4 = scaleChips(cMajor(), ScaleColour::Sus4, shippedCatalogue(), {});

    CHECK(namesOf(sus2) == namesOfChords({"Csus2", "Dsus2", "Esus2", "Fsus2", "Gsus2", "Asus2", "Bsus2"}));
    CHECK(numeralsOf(sus2) ==
          std::vector<std::string>{"Isus2", "IIsus2", "IIIsus2", "IVsus2", "Vsus2", "VIsus2", "VIIsus2"});
    CHECK(namesOf(sus4) == namesOfChords({"Csus4", "Dsus4", "Esus4", "Fsus4", "Gsus4", "Asus4", "Bsus4"}));
}

TEST_CASE("inversion chips put the third or fifth in the bass", "[scale-chips]")
{
    const auto first = scaleChips(cMajor(), ScaleColour::FirstInversion, shippedCatalogue(), {});
    const auto second = scaleChips(cMajor(), ScaleColour::SecondInversion, shippedCatalogue(), {});

    CHECK(namesOf(first) == namesOfChords({"C/E", "Dm/F", "Em/G", "F/A", "G/B", "Am/C", "Bdim/D"}));
    CHECK(numeralsOf(first) == std::vector<std::string>{"I6", "ii6", "iii6", "IV6", "V6", "vi6", "vii°6"});
    CHECK(numeralsOf(second) == std::vector<std::string>{"I64", "ii64", "iii64", "IV64", "V64", "vi64", "vii°64"});
}

TEST_CASE("A minor pentatonic colours use A minor", "[scale-chips]")
{
    const auto pentatonic = key(theory::Letter::A, 0, "minor-pentatonic");
    const auto minor = key(theory::Letter::A, 0, "aeolian");

    for (const auto colour : {ScaleColour::Sevenths, ScaleColour::Sus2, ScaleColour::FirstInversion})
    {
        CHECK(chordsOf(scaleChips(pentatonic, colour, shippedCatalogue(), {})) ==
              chordsOf(scaleChips(minor, colour, shippedCatalogue(), {})));
    }
}

TEST_CASE("A minor pentatonic chips show the notes outside the pentatonic", "[scale-chips]")
{
    const auto pentatonic = key(theory::Letter::A, 0, "minor-pentatonic");
    using enum ScaleFit;

    CHECK(fitsOf(scaleChips(pentatonic, ScaleColour::Triads, shippedCatalogue(), {})) ==
          std::vector{Inside, Outside, Inside, OneNoteOutside, OneNoteOutside, OneNoteOutside, OneNoteOutside});
}

TEST_CASE("a seven-note scale's triad chips are all inside", "[scale-chips]")
{
    CHECK(std::ranges::all_of(fitsOf(scaleChips(cMajor(), ScaleColour::Triads, shippedCatalogue(), {})),
                              [](const ScaleFit fit) { return fit == ScaleFit::Inside; }));
}

TEST_CASE("every colour chip has a shape that is not very hard", "[scale-chips]")
{
    guitar::Setup setup;
    setup.library = &shippedShapes();
    const auto sources = setup.sources(shippedCatalogue(), 1);
    const std::vector<theory::Scale> keys{
        cMajor(),
        key(theory::Letter::G, 0, "major"),
        key(theory::Letter::D, 0, "major"),
        key(theory::Letter::A, 0, "major"),
        key(theory::Letter::E, 0, "major"),
        key(theory::Letter::F, 0, "major"),
        key(theory::Letter::A, 0, "aeolian"),
        key(theory::Letter::E, 0, "aeolian"),
    };

    for (const auto& scale : keys)
    {
        for (const auto colour : kScaleColours)
        {
            for (const auto& chip : scaleChips(scale, colour, shippedCatalogue(), {}))
            {
                INFO(chip.name);
                const auto shape = guitar::bestShape(chip.chord, {}, sources);
                REQUIRE(shape.has_value());
                CHECK(shape->level != guitar::Difficulty::VeryHard);
            }
        }
    }
}

TEST_CASE("A blues colours use A minor", "[scale-chips]")
{
    const auto blues = key(theory::Letter::A, 0, "blues");
    const auto minor = key(theory::Letter::A, 0, "aeolian");

    for (const auto colour : kScaleColours)
    {
        CHECK(chordsOf(scaleChips(blues, colour, shippedCatalogue(), {})) ==
              chordsOf(scaleChips(minor, colour, shippedCatalogue(), {})));
    }
}

TEST_CASE("C major blues colours use C major", "[scale-chips]")
{
    const auto blues = key(theory::Letter::C, 0, "major-blues");

    for (const auto colour : kScaleColours)
    {
        CHECK(chordsOf(scaleChips(blues, colour, shippedCatalogue(), {})) ==
              chordsOf(scaleChips(cMajor(), colour, shippedCatalogue(), {})));
    }
}
