// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Roman.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/text/Join.h"
#include "engine/theory/Constants.h"
#include "engine/theory/harmony/Diatonic.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

RomanNumeral numeral(const std::string_view chord, const Scale& scale, const DisplayOptions& options = {})
{
    return romanNumeral(chordOf(chord), scale, shippedCatalogue(), options);
}

RomanNumeral numeral(const Chord& chord, const Scale& scale, const DisplayOptions& options = {})
{
    return romanNumeral(chord, scale, shippedCatalogue(), options);
}

std::expected<std::vector<Chord>, ParseError> parseNumerals(const std::string_view text, const Scale& scale,
                                                            const DisplayOptions& options)
{
    return parseRoman(text, scale, shippedCatalogue(), options);
}

RomanNumeral checkRoundTrip(const Chord& chord, const Scale& scale, const DisplayOptions& options = {})
{
    auto rendered = numeral(chord, scale, options);
    INFO("rendered as " << rendered.text());
    const auto parsed = parseNumerals(rendered.text(), scale, options);
    REQUIRE(parsed.has_value());
    CHECK(parsed->front() == chord);
    return rendered;
}

} // namespace

TEST_CASE("diatonic chords get case and quality marks and degrees", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("C", cMajor).text() == "I");
    CHECK(numeral("Dm", cMajor).text() == "ii");
    CHECK(numeral("G7", cMajor).text() == "V7");
    CHECK(numeral("Bdim", cMajor).text() == "vii°");
    CHECK(numeral("Bm7b5", cMajor).text() == "viiø7");
    CHECK(numeral("Bdim7", cMajor).text() == "vii°7");
    CHECK(numeral("Cmaj7", cMajor).text() == "Imaj7");
    CHECK(numeral("Caug", cMajor).text() == "I+");
    CHECK(numeral("Dm9", cMajor).text() == "ii9");
    CHECK(numeral("G7sus4", cMajor).text() == "V7sus4");
    CHECK(numeral("Cadd9", cMajor).text() == "Iadd9");

    CHECK(numeral("Cmaj7", cMajor, {.symbolStyle = SymbolStyle::Jazz}).text() == "IΔ7");
}

TEST_CASE("the major-of-tonic reference measures borrowed chords against major", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    constexpr DisplayOptions kOptions{.numeralReference = NumeralReference::MajorOfTonic};
    const auto flatSeven = numeral("Bb", cMajor, kOptions);
    CHECK(flatSeven.text() == "bVII");
    CHECK(flatSeven.degree == 7);
    CHECK(flatSeven.alteration == kFlat);
    CHECK(flatSeven.function == FunctionName::Subtonic);
    CHECK(numeral("Ab", cMajor, kOptions).text() == "bVI");

    constexpr DisplayOptions kUnicode{.accidentals = Accidentals::Unicode,
                                      .numeralReference = NumeralReference::MajorOfTonic};
    CHECK(numeral("Bb", cMajor, kUnicode).text() == "♭VII");

    const auto cDorian = key(Letter::C, 0, "dorian");
    CHECK(numeral("Bb", cDorian, kOptions).text() == "bVII");
    CHECK(numeral("Eb", cDorian, kOptions).text() == "bIII");
    CHECK(numeral("Adim", cDorian, kOptions).text() == "vi°");
}

TEST_CASE("the current-scale reference measures against the key's own scale", "[roman]")
{
    const auto cDorian = key(Letter::C, 0, "dorian");
    constexpr DisplayOptions kOptions{.numeralReference = NumeralReference::CurrentScale};
    CHECK(numeral("Bb", cDorian, kOptions).text() == "VII");
    CHECK(numeral("Eb", cDorian, kOptions).text() == "III");
    CHECK(numeral("F", cDorian, kOptions).text() == "IV");
    CHECK_FALSE(numeral("F", cDorian, kOptions).fellBack);

    const auto pentatonic = numeral("Bb", key(Letter::C, 0, "major-pentatonic"), kOptions);
    CHECK(pentatonic.text() == "bVII");
    CHECK(pentatonic.fellBack);
}

TEST_CASE("inversions use figured bass or slash degrees", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("C/E", cMajor).text() == "I6");
    CHECK(numeral("C/E", cMajor).inversion == 1);
    CHECK(numeral("C/G", cMajor).text() == "I64");
    CHECK(numeral("G7/B", cMajor).text() == "V65");
    CHECK(numeral("G7/D", cMajor).text() == "V43");
    CHECK(numeral("G7/F", cMajor).text() == "V42");
    CHECK(numeral("Bm7b5/D", cMajor).text() == "viiø65");
    CHECK(numeral("Cmaj7/E", cMajor).text() == "Imaj65");
    CHECK(numeral("Csus4/G", cMajor).text() == "Isus4/5");
    CHECK(numeral("C/D", cMajor).text() == "I/2");
    CHECK(numeral("C/D", cMajor).inversion == -1);

    constexpr DisplayOptions kSlash{.inversionStyle = InversionStyle::SlashDegree};
    CHECK(numeral("C/E", cMajor, kSlash).text() == "I/3");
    CHECK(numeral("G7/F", cMajor, kSlash).text() == "V7/b7");
}

TEST_CASE("degrees have function names", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("G", cMajor).function == FunctionName::Dominant);
    CHECK(numeral("Bdim", cMajor).function == FunctionName::LeadingTone);
    CHECK(numeral("F", cMajor).function == FunctionName::Subdominant);
    CHECK(functionNameText(FunctionName::LeadingTone) == "Leading tone");
    CHECK(functionNameText(FunctionName::Submediant) == "Submediant");
}

TEST_CASE("roman numerals parse into chords", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    const auto chords = parseNumerals("ii7 V7 Imaj7", cMajor, {});
    REQUIRE(chords.has_value());
    REQUIRE(chords->size() == 3);
    CHECK((*chords)[0] == chordOf("Dm7"));
    CHECK((*chords)[1] == chordOf("G7"));
    CHECK((*chords)[2] == chordOf("Cmaj7"));

    CHECK(parseNumerals("bVII, IV, I", cMajor, {}).value() ==
          std::vector<Chord>{chordOf("Bb"), chordOf("F"), chordOf("C")});
    CHECK(parseNumerals("V65", cMajor, {}).value().front() == chordOf("G7/B"));
    CHECK(parseNumerals("I6", cMajor, {}).value().front() == chordOf("C/E"));
    CHECK(parseNumerals("vii°7", cMajor, {}).value().front() == chordOf("Bdim7"));
    CHECK(parseNumerals("viiø7", cMajor, {}).value().front() == chordOf("Bm7b5"));
    CHECK(parseNumerals("iv", cMajor, {}).value().front() == chordOf("Fm"));
    CHECK(parseNumerals("V/5", cMajor, {}).value().front() == chordOf("G/D"));
    CHECK(parseNumerals("I(add6)", cMajor, {}).value().front() == chordOf("Cadd6"));
    CHECK(parseNumerals("VIIb5", cMajor, {}).value().front() == chordOf("B(b5)"));
    CHECK(parseNumerals("I#11", cMajor, {}).value().front() == chordOf("C(#11)"));

    const auto cDorian = key(Letter::C, 0, "dorian");
    CHECK(parseNumerals("VII", cDorian, {}).value().front() == chordOf("Bb"));
    CHECK(parseNumerals("VII", cDorian, {.numeralReference = NumeralReference::MajorOfTonic}).value().front() ==
          chordOf("B"));
}

TEST_CASE("roman numeral parse errors point at the token", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(parseNumerals("X", cMajor, {}).error().position == 0);
    CHECK(parseNumerals("ii7 Q", cMajor, {}).error().position == 4);
    CHECK(parseNumerals("V7/x", cMajor, {}).error().position == 3);
    CHECK_FALSE(parseNumerals("I6/b7", cMajor, {}).has_value());
    CHECK_FALSE(parseNumerals("", cMajor, {}).has_value());
}

TEST_CASE("rendered numerals parse back to the same chord", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    for (const std::string text :
         {"I",   "ii",  "iii",   "IV",    "V7",    "vi",  "vii°",   "bVII", "I6",   "I64", "V65",
          "V43", "V42", "Imaj7", "viiø7", "vii°7", "ii9", "V7sus4", "iv",   "bIII", "I+"})
    {
        INFO(text);
        const auto chords = parseNumerals(text, cMajor, {});
        REQUIRE(chords.has_value());
        CHECK(romanNumeral(chords->front(), cMajor, shippedCatalogue(), {}).text() == text);
    }
}

TEST_CASE("sixth chords are written so they do not read as inversions", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("C6", cMajor).text() == "I(6)");
    CHECK(numeral("Cm6", cMajor).text() == "i(6)");

    for (const std::string symbol : {"C6", "Cm6", "C69", "Cm69"})
    {
        INFO(symbol);
        const auto chord = chordOf(symbol);
        const auto text = numeral(symbol, cMajor).text();
        INFO(text);
        const auto parsed = parseNumerals(text, cMajor, {});
        REQUIRE(parsed.has_value());
        CHECK(parsed->front().pitchClasses() == chord.pitchClasses());
        CHECK(parsed->front().bass() == chord.bass());
    }
}

TEST_CASE("seventh-chord inversion figures accept every major marker", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    for (const std::string marker : {"maj", "Maj", "MAJ", "ma", "Ma", "M", "Δ", "△", "^"})
    {
        for (const auto& [figure, symbol] : std::array<std::pair<std::string_view, std::string_view>, 3>{
                 {{"65", "Gmaj7/B"}, {"43", "Gmaj7/D"}, {"42", "Gmaj7/F#"}}})
        {
            const auto text = "V" + marker + std::string(figure);
            INFO(text);
            const auto chords = parseNumerals(text, cMajor, {});
            REQUIRE(chords.has_value());
            CHECK(chords->front() == chordOf(symbol));
        }
    }
}

TEST_CASE("two-note chords on every degree render numerals that parse back", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("G5", cMajor).text() == "V5");
    CHECK(numeral("Cno5", cMajor).text() == "Ino5");
    CHECK(numeral("Dmno5", cMajor).text() == "iino5");

    const std::vector intervals{kMinorSecond,     kMajorSecond,     kMinorThird,   kMajorThird,       kPerfectFourth,
                                kAugmentedFourth, kDiminishedFifth, kPerfectFifth, kAugmentedFifth,   kMinorSixth,
                                kMajorSixth,      kMinorSeventh,    kMajorSeventh, kDiminishedSeventh};
    for (const auto& root : cMajor.notes())
    {
        for (const auto& interval : intervals)
        {
            for (const auto& chord : {Chord(root, {interval}), Chord(root, {interval}, transpose(root, interval))})
            {
                INFO(formatNote(root) << " + " << interval.token());
                checkRoundTrip(chord, cMajor);
            }
        }
    }
}

TEST_CASE("every catalogue quality on every degree renders a numeral that parses back", "[roman]")
{
    const auto roundTrips = [](const Scale& scale, const DisplayOptions& options)
    {
        for (const auto& quality : shippedCatalogue().qualities())
        {
            std::vector<std::vector<Interval>> formulas{quality.formula};
            for (const auto& optional : quality.optional)
            {
                formulas.push_back(quality.formula);
                std::erase(formulas.back(), optional);
            }
            for (const auto& formula : formulas)
            {
                for (const auto& root : scale.notes())
                {
                    const Chord chord(root, formula);
                    INFO(quality.id << " as " << guitarcomposer::text::joined(tokensOf(chord), " ") << " on "
                                    << formatNote(root));
                    checkRoundTrip(chord, scale, options);
                }
            }
        }
    };

    for (const auto symbolStyle : {SymbolStyle::Pop, SymbolStyle::Jazz})
    {
        for (const auto accidentals : {Accidentals::Ascii, Accidentals::Unicode})
        {
            for (const auto reference : {NumeralReference::CurrentScale, NumeralReference::MajorOfTonic})
            {
                const DisplayOptions options{
                    .symbolStyle = symbolStyle, .accidentals = accidentals, .numeralReference = reference};
                roundTrips(key(Letter::C, 0, "major"), options);
                roundTrips(key(Letter::A, 0, "aeolian"), options);
            }
        }
    }
}

TEST_CASE("chords without a catalogue quality are written as changes that parse back", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    const auto& catalogue = testCatalogue();
    constexpr DisplayOptions kOptions{.secondaryNumerals = false};
    for (const auto& [symbol, text] :
         std::array<std::pair<std::string_view, std::string_view>, 7>{{{"C(b9,#11)", "Iaddb9add#11"},
                                                                       {"C7(b9,#11)", "I7addb9add#11"},
                                                                       {"Dm(add11)", "iiadd11"},
                                                                       {"Bdim(addb9)", "viib5addb9"},
                                                                       {"Gsus4(add13)/D", "Vsus4add13/5"},
                                                                       {"Bdim7(add11)", "vii°7add11"},
                                                                       {"C9(no5)", "I9no5"}}})
    {
        INFO(symbol);
        const auto chord = chordOf(symbol);
        CHECK(romanNumeral(chord, cMajor, catalogue, kOptions).text() == text);
        const auto parsed = parseRoman(text, cMajor, catalogue, kOptions);
        REQUIRE(parsed.has_value());
        CHECK(parsed->front() == chord);
    }
}

TEST_CASE("chords with an uncatalogued spelling render numerals that parse back", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    for (const std::string_view symbol : {"C7#5b5", "Cdim7#5", "Cdim7(add4)(add6)", "Cm9b11#5b9"})
    {
        INFO(symbol);
        checkRoundTrip(chordOf(symbol), cMajor);
    }
}

TEST_CASE("secondary numerals parse in the key of their target", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(parseNumerals("V7/V", cMajor, {}).value().front() == chordOf("D7"));
    CHECK(parseNumerals("V/vi", cMajor, {}).value().front() == chordOf("E"));
    CHECK(parseNumerals("V/#iv", cMajor, {}).value().front() == chordOf("C#"));
    CHECK(parseNumerals("V/ii", cMajor, {}).value().front() == chordOf("A"));
    CHECK(parseNumerals("vii°7/V", cMajor, {}).value().front() == chordOf("F#dim7"));
    CHECK(parseNumerals("vii°7/vi", cMajor, {}).value().front() == chordOf("G#dim7"));
    CHECK(parseNumerals("ii7/V", cMajor, {}).value().front() == chordOf("Am7"));
    CHECK(parseNumerals("IV/IV", cMajor, {}).value().front() == chordOf("Bb"));
    CHECK(parseNumerals("V65/V", cMajor, {}).value().front() == chordOf("D7/F#"));
    CHECK(parseNumerals("V7/bIII", key(Letter::C, 0, "aeolian"), {.numeralReference = NumeralReference::MajorOfTonic})
              .value()
              .front() == chordOf("Bb7"));
}

TEST_CASE("errors inside a secondary numeral report the whole token", "[roman]")
{
    const auto error = parseNumerals("ii V7x/V", key(Letter::C, 0, "major"), {}).error();
    CHECK(error.token == "V7x/V");
    CHECK(error.position == 4);
}

TEST_CASE("secondary numerals allow one slash level", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(parseNumerals("V/V/V", cMajor, {}).error().position == 2);
    CHECK(parseNumerals("ii V/x", cMajor, {}).error().position == 5);
}

TEST_CASE("applied dominants and leading-tone chords render as secondary numerals", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("D7", cMajor).text() == "V7/V");
    CHECK(numeral("E", cMajor).text() == "V/vi");
    CHECK(numeral("A7", cMajor).text() == "V7/ii");
    CHECK(numeral("C7", cMajor).text() == "V7/IV");
    CHECK(numeral("B7", cMajor).text() == "V7/iii");
    CHECK(numeral("A7b9", cMajor).text() == "V7b9/ii");
    CHECK(numeral("F#dim7", cMajor).text() == "vii°7/V");
    CHECK(numeral("C#dim7", cMajor).text() == "vii°7/ii");
    CHECK(numeral("G#dim", cMajor).text() == "vii°/vi");
    CHECK(numeral("F#m7b5", cMajor).text() == "viiø7/V");
    CHECK(numeral("D7/F#", cMajor).text() == "V65/V");

    const auto applied = numeral("D7", cMajor);
    CHECK(applied.secondary == SecondaryTarget{.degree = 5, .alteration = 0});
    CHECK(applied.degree == 2);
    CHECK(applied.function == FunctionName::Supertonic);
}

TEST_CASE("chords that are diatonic or not applied keep their plain numerals", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("G7", cMajor).text() == "V7");
    CHECK_FALSE(numeral("G7", cMajor).secondary.has_value());
    CHECK(numeral("Bdim", cMajor).text() == "vii°");
    CHECK(numeral("Bb", cMajor).text() == "bVII");
    CHECK(numeral("Eb7", cMajor).text() == "bIII7");
    CHECK_FALSE(numeral("Fb7", cMajor).secondary.has_value());
    CHECK_FALSE(numeral("Cb7", cMajor).secondary.has_value());
    CHECK(numeral("Dadd9", cMajor).text() == "IIadd9");
    CHECK(numeral("D7sus4", cMajor).text() == "II7sus4");
    CHECK(numeral("D7", key(Letter::C, 0, "major-pentatonic")).text() == "II7");

    constexpr DisplayOptions kOff{.secondaryNumerals = false};
    CHECK(numeral("D7", cMajor, kOff).text() == "II7");
    CHECK_FALSE(numeral("D7", cMajor, kOff).secondary.has_value());
    CHECK(parseNumerals("V7/V", cMajor, kOff).value().front() == chordOf("D7"));
}

TEST_CASE("secondary targets follow the key and the reference convention", "[roman]")
{
    const auto cMinor = key(Letter::C, 0, "aeolian");
    CHECK(numeral("D7", cMinor).text() == "V7/v");
    CHECK(numeral("F7", cMinor).text() == "V7/VII");
    CHECK(numeral("Bb7", cMinor).text() == "VII7");
    CHECK(numeral("F7", cMinor, {.numeralReference = NumeralReference::MajorOfTonic}).text() == "V7/bVII");
    CHECK_FALSE(numeral("G7", cMinor).secondary.has_value());

    constexpr DisplayOptions kUnicode{.accidentals = Accidentals::Unicode,
                                      .numeralReference = NumeralReference::MajorOfTonic};
    CHECK(numeral("F7", cMinor, kUnicode).text() == "V7/♭VII");

    constexpr DisplayOptions kSlash{.inversionStyle = InversionStyle::SlashDegree};
    CHECK(numeral("D7/F#", key(Letter::C, 0, "major"), kSlash).text() == "V7/3/V");
    CHECK(numeral("D/A", key(Letter::C, 0, "major"), kSlash).text() == "V/5/V");
    CHECK(parseNumerals("V7/3/V", key(Letter::C, 0, "major"), kSlash).value().front() == chordOf("D7/F#"));
}

TEST_CASE("major triads on the tonic and the fourth stay plain in minor keys", "[roman]")
{
    const auto cMinor = key(Letter::C, 0, "aeolian");
    CHECK(numeral("C", cMinor).text() == "I");
    CHECK_FALSE(numeral("C", cMinor).secondary.has_value());
    CHECK(numeral("F", cMinor).text() == "IV");
    CHECK_FALSE(numeral("F", cMinor).secondary.has_value());
    CHECK(numeral("C7", cMinor).text() == "V7/iv");

    CHECK(numeral("D", key(Letter::A, 0, "aeolian")).text() == "IV");
    CHECK(numeral("C", key(Letter::C, 0, "dorian")).text() == "I");
}

TEST_CASE("applied chords on chromatic roots render numerals that parse back", "[roman]")
{
    std::int32_t secondaryCount = 0;

    for (const auto& scale : {key(Letter::C, 0, "major"), key(Letter::A, 0, "aeolian")})
    {
        for (const auto reference : {NumeralReference::MajorOfTonic, NumeralReference::CurrentScale})
        {
            for (const auto style : {InversionStyle::FiguredBass, InversionStyle::SlashDegree})
            {
                const DisplayOptions options{.numeralReference = reference, .inversionStyle = style};
                for (constexpr std::array kRoots{"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
                     const auto* root : kRoots)
                {
                    for (constexpr std::array kQualities{"", "7", "9", "dim", "dim7", "m7b5"};
                         const auto* quality : kQualities)
                    {
                        for (const Chord rootPosition = chordOf(std::string(root) + quality);
                             const auto& bass : rootPosition.notes())
                        {
                            INFO("chord " << root << quality);
                            const auto rendered = checkRoundTrip(rootPosition.withBass(bass), scale, options);
                            secondaryCount += rendered.secondary.has_value() ? 1 : 0;
                        }
                    }
                }
            }
        }
    }
    CHECK(secondaryCount > 0);
}

TEST_CASE("diatonic chords never render as secondary numerals", "[roman]")
{
    for (const auto* mode : {"major", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian",
                             "harmonic-minor", "melodic-minor"})
    {
        for (const auto stack : {Stack::Triads, Stack::Sevenths})
        {
            for (const auto& [degree, chord] : diatonicChords(key(Letter::C, 0, mode), stack))
            {
                const auto rendered = numeral(chord, key(Letter::C, 0, mode));
                INFO(mode << " degree " << degree << " rendered " << rendered.text());
                CHECK_FALSE(rendered.secondary.has_value());
            }
        }
    }
}

TEST_CASE("numeral parts split the degree from its quality", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("Cmaj7", cMajor).parts == NumeralText{.base = "I", .raised = "maj7"});
    CHECK(numeral("Bm7b5", cMajor).parts == NumeralText{.base = "vii", .raised = "ø7"});
    CHECK(numeral("Bdim", cMajor).parts == NumeralText{.base = "vii", .raised = "°"});
}

TEST_CASE("a numeral without a quality has no raised part", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("Am", cMajor).parts == NumeralText{.base = "vi"});
    CHECK(numeral("Bb", cMajor).parts == NumeralText{.base = "bVII"});
}

TEST_CASE("inversions are raised", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    constexpr DisplayOptions kSlash{.inversionStyle = InversionStyle::SlashDegree};
    CHECK(numeral("C/E", cMajor).parts == NumeralText{.base = "I", .raised = "6"});
    CHECK(numeral("G7/B", cMajor).parts == NumeralText{.base = "V", .raised = "65"});
    CHECK(numeral("C/E", cMajor, kSlash).parts == NumeralText{.base = "I", .raised = "/3"});
}

TEST_CASE("a secondary target follows the raised part", "[roman]")
{
    const auto cMajor = key(Letter::C, 0, "major");
    CHECK(numeral("D7", cMajor).parts == NumeralText{.base = "V", .raised = "7", .target = "/V"});
    constexpr DisplayOptions kSlash{.inversionStyle = InversionStyle::SlashDegree};
    CHECK(numeral("D7/F#", cMajor, kSlash).parts == NumeralText{.base = "V", .raised = "7/3", .target = "/V"});
}
