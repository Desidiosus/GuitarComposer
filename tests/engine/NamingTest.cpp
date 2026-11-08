// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/Naming.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/ChordParser.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

const Catalogue& majorOnlyCatalogue()
{
    static const Catalogue kCatalogue = Catalogue::fromJson(
                                            R"({"format": "guitarcomposer.chords", "version": 1, "qualities": [
                {"id": "maj", "formula": ["1","3","5"], "symbol": {"pop": "", "long": "major"}, "complexity": 1}]})",
                                            R"({"format": "guitarcomposer.scales", "version": 1, "scales": []})")
                                            .value();
    return kCatalogue;
}

ChordName named(std::vector<std::int32_t> midi, const DisplayOptions& options = {}, const SpellingContext& context = {},
                const Catalogue& catalogue = testCatalogue())
{
    const auto name = nameNotes(NoteInput::fromMidi(midi), catalogue, context, options);
    REQUIRE(name.has_value());
    return *name;
}

DisplayOptions style(const SymbolStyle symbolStyle, const Accidentals accidentals = Accidentals::Ascii)
{
    DisplayOptions options;
    options.symbolStyle = symbolStyle;
    options.accidentals = accidentals;
    return options;
}

} // namespace

TEST_CASE("note input from pitch classes counts the bass", "[naming]")
{
    const auto input = NoteInput::fromPitchClasses(PitchClassSet().with(4), 0);
    CHECK(input.noteCount == 2);
    CHECK(input.pitchClasses.size() == 2);
}

TEST_CASE("dictionary chords are named from their notes", "[naming]")
{
    CHECK(named({60, 64, 67}).text == "C");
    CHECK(named({64, 67, 72}).text == "C/E");
    CHECK(named({60, 63, 66, 69}).text == "Cdim7");
    CHECK(named({57, 60, 64, 67}).text == "Am7");
    CHECK(named({60, 64, 67}).rule == NameRule::Dictionary);

    DisplayOptions noSlash;
    noSlash.showSlashBass = false;
    CHECK(named({64, 67, 72}, noSlash).text == "C");
}

TEST_CASE("ambiguous sets prefer triads for three notes and simple bass readings", "[naming]")
{
    CHECK(named({60, 64, 69}).text == "Am/C");
    CHECK(named({60, 64, 67, 69}).text == "C6");
    CHECK(named({59, 62, 65, 67}, {}, {}, shippedCatalogue()).text == "G7/B");
}

TEST_CASE("optional tones may be missing", "[naming]")
{
    const auto name = named({60, 64, 70});
    CHECK(name.text == "C7");
    CHECK_FALSE(name.exactMatch);
    CHECK(name.chord.formula() == std::vector<Interval>{kPerfectUnison, kMajorThird, kMinorSeventh});
}

TEST_CASE("names render in every symbol style", "[naming]")
{
    const std::vector cMajorSeventh{60, 64, 67, 71};
    CHECK(named(cMajorSeventh, style(SymbolStyle::Pop)).text == "Cmaj7");
    CHECK(named(cMajorSeventh, style(SymbolStyle::Jazz)).text == "CΔ7");
    CHECK(named(cMajorSeventh, style(SymbolStyle::Long)).text == "C major seventh");
    CHECK(named(cMajorSeventh, style(SymbolStyle::Harte)).text == "C:maj7");
    CHECK(named({64, 67, 71, 72}, style(SymbolStyle::Long)).text == "C major seventh over E");
    CHECK(named({64, 67, 72}, style(SymbolStyle::Harte)).text == "C:maj/3");
}

TEST_CASE("Unicode accidentals apply to roots and alterations", "[naming]")
{
    CHECK(named({60, 64, 67, 70, 75}, style(SymbolStyle::Pop, Accidentals::Unicode)).text == "C7♯9");
    CHECK(named({63, 67, 70}, style(SymbolStyle::Pop, Accidentals::Unicode)).text == "E♭");
}

TEST_CASE("the spelling context decides enharmonic roots", "[naming]")
{
    CHECK(named({63, 67, 70}).text == "Eb");

    const auto& catalogue = testdata::testCatalogue();
    const SpellingContext eMajor{Scale(Note(Letter::E, kNatural), *catalogue.scale("major"))};
    CHECK(named({63, 66, 70}, {}, eMajor).text == "D#m");

    DisplayOptions sharps;
    sharps.spelling = SpellingPolicy::Sharps;
    CHECK(named({63, 67, 70}, sharps).text == "D#");
}

TEST_CASE("a slash bass that needs a double accidental takes the simpler name", "[naming]")
{
    DisplayOptions sharps;
    sharps.spelling = SpellingPolicy::Sharps;

    CHECK(named({55, 63, 70, 73}, sharps, {}, shippedCatalogue()).text == "D#7/G");
}

TEST_CASE("single notes and octaves and dyads without a match have fallback names", "[naming]")
{
    const auto& catalogue = majorOnlyCatalogue();
    CHECK(named({60}, {}, {}, catalogue).text == "C");
    CHECK(named({60}, {}, {}, catalogue).rule == NameRule::SingleNote);
    CHECK(named({60, 72}, {}, {}, catalogue).text == "C octave");
    CHECK(named({60, 67}, {}, {}, catalogue).text == "C–G (perfect fifth)");
    CHECK(named({60, 67}, {}, {}, catalogue).rule == NameRule::Dyad);
    CHECK(named({60, 63}, {}, {}, catalogue).text == "C–Eb (minor third)");
    CHECK(named({53, 59}, {}, {}, catalogue).text == "F–B (augmented fourth)");
}

TEST_CASE("dyads spell the upper note from the lower one", "[naming]")
{
    const auto& catalogue = majorOnlyCatalogue();
    CHECK(named({61, 63}, {}, {}, catalogue).text == "C#–D# (major second)");
    CHECK(named({66, 68}, {}, {}, catalogue).text == "F#–G# (major second)");
    CHECK(named({61, 70}, {}, {}, catalogue).text == "C#–A# (major sixth)");
    CHECK(named({60, 61}, {}, {}, catalogue).text == "C–Db (minor second)");
    CHECK(named({63, 64}, {}, {}, catalogue).text == "D#–E (minor second)");
    CHECK(named({60, 66}, {}, {}, catalogue).text == "C–F# (augmented fourth)");
    CHECK(named({70, 77}, {}, {}, testCatalogue()).text == "Bb5");

    DisplayOptions flats;
    flats.spelling = SpellingPolicy::Flats;
    CHECK(named({60, 66}, flats, {}, catalogue).text == "C–Gb (diminished fifth)");
    CHECK(named({61, 62}, flats, {}, catalogue).text == "C#–D (minor second)");
}

TEST_CASE("two-note sets are named from the catalogue before an interval fallback", "[naming]")
{
    const std::vector<std::pair<std::vector<std::int32_t>, std::string>> expected{
        {{60, 67}, "C5"},
        {{55, 60}, "C5/G"},
        {{43, 48, 55}, "C5/G"},
        {{60, 64}, "Cno5"},
        {{64, 72}, "Cno5/E"},
        {{60, 63}, "Cmno5"},
        {{60, 69}, "Amno5/C"},
        {{60, 68}, "Abno5/C"},
        {{60, 65}, "F5/C"},
        {{60, 62}, "C–D (major second)"},
        {{60, 71}, "C–B (major seventh)"},
        {{60, 66}, "C–F# (augmented fourth)"},
    };
    for (const auto& [midi, text] : expected)
    {
        INFO(text);
        const auto name = named(midi, {}, {}, shippedCatalogue());
        CHECK(name.text == text);
        CHECK(describeChord(name.chord, shippedCatalogue(), {}).text == text);
    }

    CHECK(describeChord(chordOf("C5/G"), shippedCatalogue(), {}).text == "C5/G");
    CHECK(describeChord(Chord(Note(Letter::C, kNatural), {kAugmentedFifth}), shippedCatalogue(), {}).text ==
          "C–G# (augmented fifth)");
    CHECK(named({60, 63}, style(SymbolStyle::Jazz), {}, shippedCatalogue()).text == "C-no5");
    CHECK(named({55, 60}, style(SymbolStyle::Long), {}, shippedCatalogue()).text == "C power chord over G");
}

TEST_CASE("two-note sets get the same name from notes and from a chord", "[naming]")
{
    const std::vector styles{style(SymbolStyle::Pop), style(SymbolStyle::Jazz), style(SymbolStyle::Long),
                             style(SymbolStyle::Harte), style(SymbolStyle::Pop, Accidentals::Unicode)};
    for (std::int32_t lowest = 0; lowest < kSemitonesPerOctave; ++lowest)
    {
        for (std::int32_t semitones = 1; semitones < kSemitonesPerOctave; ++semitones)
        {
            for (const auto& options : styles)
            {
                const auto name = named({48 + lowest, 48 + lowest + semitones}, options, {}, shippedCatalogue());
                INFO("named " << name.text);
                const Note bass = name.chord.bass().value_or(name.chord.root());
                const auto notes = name.chord.notes();
                const auto other = std::ranges::find_if(notes, [&](const Note note)
                                                        { return note.pitchClass() != bass.pitchClass(); });
                REQUIRE(other != notes.end());

                CHECK(describeChord(Chord(bass, {intervalBetween(bass, *other)}), shippedCatalogue(), options).text ==
                      name.text);
                CHECK(describeChord(Chord(*other, {intervalBetween(*other, bass)}, bass), shippedCatalogue(), options)
                          .text == name.text);
                if (const auto parsed = parseChord(name.text); parsed && std::holds_alternative<Chord>(*parsed))
                {
                    CHECK(describeChord(std::get<Chord>(*parsed), shippedCatalogue(), options).text == name.text);
                }
            }
        }
    }
}

TEST_CASE("unmatched sets fall back to a triad plus extras and then a note list", "[naming]")
{
    const auto& catalogue = majorOnlyCatalogue();
    const auto extras = named({60, 61, 64, 66, 67}, {}, {}, catalogue);
    CHECK(extras.rule == NameRule::TriadPlusExtras);
    CHECK(extras.text == "C(b9, #11)");
    CHECK(named({60, 61, 64, 66, 67}, style(SymbolStyle::Pop, Accidentals::Unicode), {}, catalogue).text ==
          "C(♭9, ♯11)");

    const auto unknown = named({60, 61, 62}, {}, {}, catalogue);
    CHECK(unknown.rule == NameRule::Unknown);
    CHECK(unknown.text == "C? (C Db D)");
}

TEST_CASE("describing a parsed chord keeps its spelling and bass", "[naming]")
{
    CHECK(describeChord(chordOf("Db/F"), testCatalogue(), {}).text == "Db/F");
    CHECK(describeChord(chordOf("C#m7"), testCatalogue(), style(SymbolStyle::Jazz)).text == "C#-7");
    CHECK(describeChord(chordOf("C7(b9,#11)"), shippedCatalogue(), {}).text == "C7b9#11");
    CHECK(describeChord(chordOf("C7(b9,#11)"), majorOnlyCatalogue(), {}).text == "C(b7, b9, #11)");
}

TEST_CASE("names of every quality on every root parse back to the same notes", "[naming]")
{
    const std::vector roots{Note(Letter::C, kNatural), Note(Letter::D, kFlat),    Note(Letter::D, kNatural),
                            Note(Letter::E, kFlat),    Note(Letter::E, kNatural), Note(Letter::F, kNatural),
                            Note(Letter::F, kSharp),   Note(Letter::G, kNatural), Note(Letter::A, kFlat),
                            Note(Letter::A, kNatural), Note(Letter::B, kFlat),    Note(Letter::B, kNatural)};
    const std::vector styles{style(SymbolStyle::Pop), style(SymbolStyle::Jazz), style(SymbolStyle::Harte),
                             style(SymbolStyle::Pop, Accidentals::Unicode),
                             style(SymbolStyle::Jazz, Accidentals::Unicode)};

    for (const auto& quality : shippedCatalogue().qualities())
    {
        for (const auto& root : roots)
        {
            const Chord chord(root, quality.formula);
            for (const auto& options : styles)
            {
                const auto text = describeChord(chord, shippedCatalogue(), options).text;
                INFO(quality.id << " on " << formatNote(root) << " rendered as " << text);
                const auto reparsed = chordOf(text);
                CHECK(reparsed.pitchClasses() == chord.pitchClasses());
            }

            std::vector<std::int32_t> midi;
            for (const auto& interval : quality.formula)
            {
                midi.push_back(48 + root.pitchClass() + interval.semitones());
            }
            for (const auto& options : styles)
            {
                const auto name = nameNotes(NoteInput::fromMidi(midi), shippedCatalogue(), {}, options);
                REQUIRE(name.has_value());
                INFO(quality.id << " on " << formatNote(root) << " named " << name->text);
                const auto reparsed = chordOf(name->text);
                CHECK(reparsed.pitchClasses() == chord.pitchClasses());
                CHECK(reparsed.bassPitchClass() == root.pitchClass());
            }
        }
    }
}

TEST_CASE("dyads and extensions and chromatic spellings name each distance alike", "[naming]")
{
    struct Distance
    {
        std::int32_t semitones;
        std::string_view interval;
        std::string_view extension;
    };
    const std::vector<Distance> distances{
        {.semitones = 1, .interval = "b2", .extension = "b9"}, {.semitones = 2, .interval = "2", .extension = "9"},
        {.semitones = 3, .interval = "b3", .extension = "#9"}, {.semitones = 4, .interval = "3", .extension = ""},
        {.semitones = 5, .interval = "4", .extension = "11"},  {.semitones = 6, .interval = "#4", .extension = "#11"},
        {.semitones = 7, .interval = "5", .extension = ""},    {.semitones = 8, .interval = "b6", .extension = "b13"},
        {.semitones = 9, .interval = "6", .extension = "13"},  {.semitones = 10, .interval = "b7", .extension = "b7"},
        {.semitones = 11, .interval = "7", .extension = "7"},
    };

    const Note c(Letter::C, kNatural);
    ScaleType rootOnly;
    rootOnly.formula = {kPerfectUnison};
    const SpellingContext outsideEveryScaleNote{Scale(c, rootOnly)};

    for (const auto& [semitones, interval, extension] : distances)
    {
        INFO(semitones << " semitones");
        const auto dyad = named({60, 60 + semitones}, {}, {}, majorOnlyCatalogue());
        REQUIRE(dyad.rule == NameRule::Dyad);
        CHECK(dyad.chord.formula().back().token() == interval);

        CHECK(spell(semitones, outsideEveryScaleNote) == transpose(c, parseInterval(interval).value()));

        if (!extension.empty())
        {
            const auto extended = named({60, 64, 67, 60 + semitones}, {}, {}, majorOnlyCatalogue());
            REQUIRE(extended.rule == NameRule::TriadPlusExtras);
            CHECK(tokensOf(extended.chord).back() == extension);
        }
    }

    const auto diminished = named({60, 63, 66, 64}, {}, {}, majorOnlyCatalogue());
    REQUIRE(diminished.rule == NameRule::TriadPlusExtras);
    CHECK(tokensOf(diminished.chord) == Tokens{"1", "b3", "b5", "b11"});
}
