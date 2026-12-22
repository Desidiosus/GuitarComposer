// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordText.h"

#include "MidiPitches.h"
#include "SessionTestData.h"
#include "engine/progression/Chord.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr std::int32_t kClusterLow = 60;
constexpr std::int32_t kClusterHigh = 67;
constexpr std::size_t kLongJunk = 40;

std::string labelOf(const ChordSlot& slot)
{
    return slotText(slot, std::nullopt, shippedCatalogue(), {}).label;
}

std::string numeralOf(const ChordSlot& slot, const std::optional<theory::Scale>& scale)
{
    return slotText(slot, scale, shippedCatalogue(), {}).numeral.text();
}

ScaleFit fitOf(const ChordSlot& slot, const std::optional<theory::Scale>& scale)
{
    return slotText(slot, scale, shippedCatalogue(), {}).fit;
}

std::vector<SlotText> amRestAndF()
{
    return {
        slotText(slot("Am", kCommonTimeBarBeats), std::nullopt, shippedCatalogue(), {}),
        slotText(noChord(kCommonTimeBarBeats), std::nullopt, shippedCatalogue(), {}),
        slotText(slot("F", kCommonTimeBarBeats), std::nullopt, shippedCatalogue(), {}),
    };
}

} // namespace

TEST_CASE("a rest slot is labelled N.C.", "[chord-text]")
{
    CHECK(labelOf(noChord(kCommonTimeBarBeats)) == "N.C.");
}

TEST_CASE("a named chord is labelled with its name", "[chord-text]")
{
    CHECK(labelOf(slot("Am7", kCommonTimeBarBeats)) == nameOf(chordOf("Am7")));
}

TEST_CASE("a lone note is labelled a unison", "[chord-text]")
{
    CHECK(labelOf({.chord = progression::Chord{.midiNotes = {kB2}}, .lengthBeats = kCommonTimeBarBeats}) == "B unison");
    CHECK(labelOf({.chord = progression::Chord{.midiNotes = {kB3, kB3}}, .lengthBeats = kCommonTimeBarBeats}) ==
          "B unison");
}

TEST_CASE("one note in two octaves is labelled an octave", "[chord-text]")
{
    CHECK(labelOf({.chord = progression::Chord{.midiNotes = {kB2, kB3}}, .lengthBeats = kCommonTimeBarBeats}) ==
          "B octave");
}

TEST_CASE("a cluster with no common name still gets a label", "[chord-text]")
{
    progression::Chord cluster;
    for (std::int32_t note = kClusterLow; note <= kClusterHigh; ++note)
    {
        cluster.midiNotes.push_back(note);
    }

    const auto label = labelOf({.chord = cluster, .lengthBeats = kCommonTimeBarBeats});

    CHECK_FALSE(label.empty());
    CHECK(label != "N.C.");
}

TEST_CASE("a slot numeral raises its quality", "[chord-text]")
{
    const auto numeral = slotText(slot("G7", kCommonTimeBarBeats), cMajor(), shippedCatalogue(), {}).numeral;
    CHECK(numeral.base == "V");
    CHECK(numeral.suffix == "7");
}

TEST_CASE("a chord shows its numeral in the scale", "[chord-text]")
{
    const auto cMajor = testdata::cMajor();
    CHECK(numeralOf(slot("Am", kCommonTimeBarBeats), cMajor) == "vi");
    CHECK(numeralOf(slot("G7", kCommonTimeBarBeats), cMajor) == "V7");
}

TEST_CASE("rests and missing scales show no numeral", "[chord-text]")
{
    CHECK(numeralOf(noChord(kCommonTimeBarBeats), cMajor()).empty());
    CHECK(numeralOf(slot("Am", kCommonTimeBarBeats), std::nullopt).empty());
}

TEST_CASE("a single pitch shows no numeral", "[chord-text]")
{
    const auto cMajor = testdata::cMajor();
    const ChordSlot unison{.chord = progression::Chord{.midiNotes = {kB3}}, .lengthBeats = kCommonTimeBarBeats};
    const ChordSlot octave{.chord = progression::Chord{.midiNotes = {kB2, kB3}}, .lengthBeats = kCommonTimeBarBeats};

    CHECK(numeralOf(unison, cMajor).empty());
    CHECK(numeralOf(octave, cMajor).empty());
}

TEST_CASE("chords fit the scale by the notes outside it", "[chord-text]")
{
    const auto cMinor = key(theory::Letter::C, 0, "aeolian");
    const ChordSlot doubledThird{.chord = progression::Chord{.midiNotes = {kC3, kE3, kG3, kC4, kE4}},
                                 .lengthBeats = kCommonTimeBarBeats};

    CHECK(fitOf(slot("Cm", kCommonTimeBarBeats), cMinor) == ScaleFit::Inside);
    CHECK(fitOf(slot("C", kCommonTimeBarBeats), cMinor) == ScaleFit::OneNoteOutside);
    CHECK(fitOf(doubledThird, cMinor) == ScaleFit::OneNoteOutside);
    CHECK(fitOf(slot("Em", kCommonTimeBarBeats), cMinor) == ScaleFit::Outside);
    CHECK(fitOf(noChord(kCommonTimeBarBeats), cMinor) == ScaleFit::Inside);
    CHECK(fitOf(slot("Em", kCommonTimeBarBeats), std::nullopt) == ScaleFit::Inside);
}

TEST_CASE("pentatonic songs number chords in the parent scale", "[chord-text]")
{
    const auto pentatonic = key(theory::Letter::A, 0, "minor-pentatonic");

    CHECK(numeralOf(slot("F", kCommonTimeBarBeats), pentatonic) == "VI");
    CHECK(numeralOf(slot("B7", kCommonTimeBarBeats), pentatonic) == "V7/v");
}

TEST_CASE("pentatonic songs fit chords by the pentatonic's own notes", "[chord-text]")
{
    const auto pentatonic = key(theory::Letter::A, 0, "minor-pentatonic");

    CHECK(fitOf(slot("Am", kCommonTimeBarBeats), pentatonic) == ScaleFit::Inside);
    CHECK(fitOf(slot("F", kCommonTimeBarBeats), pentatonic) == ScaleFit::OneNoteOutside);
}

TEST_CASE("a blues song keeps its blue note inside", "[chord-text]")
{
    const auto blues = key(theory::Letter::A, 0, "blues");

    CHECK(fitOf(slot("Adim", kCommonTimeBarBeats), blues) == ScaleFit::Inside);
    CHECK(fitOf(slot("F", kCommonTimeBarBeats), blues) == ScaleFit::OneNoteOutside);
}

TEST_CASE("typing a chord name reads the chord", "[chord-text]")
{
    CHECK(readTyping("Am7", "", std::nullopt) == TypingOutcome{TypedName{chordOf("Am7")}});
}

TEST_CASE("an empty or N.C. entry means a rest", "[chord-text]")
{
    for (const auto* typed : {"", "   ", "N.C."})
    {
        CHECK(readTyping(typed, "C", chordOf("C")) == TypingOutcome{TypedRest{}});
    }
}

TEST_CASE("unchanged text leaves the chord alone", "[chord-text]")
{
    CHECK(readTyping("C E G", "C E G", std::nullopt) == TypingOutcome{TypedUnchanged{}});
}

TEST_CASE("typing the chord already shown leaves it alone", "[chord-text]")
{
    CHECK(readTyping("C", "C", chordOf("C")) == TypingOutcome{TypedUnchanged{}});
    CHECK(readTyping(" C ", "Cmaj", chordOf("C")) == TypingOutcome{TypedUnchanged{}});
}

TEST_CASE("a name with no note at the start asks for one", "[chord-text]")
{
    CHECK(readTyping("Hm7", "", std::nullopt) ==
          TypingOutcome{TypingProblem{"Start the chord with a note, like A or F♯."}});
}

TEST_CASE("a name with no note at the start is a problem while typing", "[chord-text]")
{
    for (const auto* typed : {"H", "x7", " m7"})
    {
        CHECK(typingStartProblem(typed) == "Start the chord with a note, like A or F♯.");
    }
}

TEST_CASE("an unfinished name is no problem while typing", "[chord-text]")
{
    for (const auto* typed : {"", " ", "C", "Cma", "F#m7/"})
    {
        CHECK_FALSE(typingStartProblem(typed).has_value());
    }
}

TEST_CASE("typing towards N.C. is no problem while typing", "[chord-text]")
{
    for (const auto* typed : {"N", "N.", "N.C", "N.C.", "NC"})
    {
        CHECK_FALSE(typingStartProblem(typed).has_value());
    }
}

TEST_CASE("a bad part of a name is quoted", "[chord-text]")
{
    CHECK(typingProblemMessage("Bmx7", {.position = 2, .token = "x", .message = "unknown"}) ==
          "Can't read x7 in this chord.");
}

TEST_CASE("a long bad part is truncated", "[chord-text]")
{
    const std::string typed = "C" + std::string(kLongJunk, 'q');
    CHECK(typingProblemMessage(typed, {.position = 1, .token = "q", .message = "unknown"}) ==
          "Can't read qqqqqqqqqqqq… in this chord.");
}

TEST_CASE("cutting a bad part never splits a sharp sign", "[chord-text]")
{
    const std::string typed = "C" + std::string(kMaxQuotedCharacters - 1, 'q') + "♯♯♯";
    CHECK(typingProblemMessage(typed, {.position = 1, .token = "q", .message = "unknown"}) ==
          "Can't read qqqqqqqqqqq♯… in this chord.");
}

TEST_CASE("a problem past the end says it isn't a chord name", "[chord-text]")
{
    CHECK(typingProblemMessage("C:maj(", {.position = 6, .token = "", .message = "missing"}) ==
          "This isn't a chord name.");
}

TEST_CASE("typing over a chord replaces it and keeps its length", "[chord-text]")
{
    auto section = fourChords();
    CHECK(applyTyping(section, 1, chordNamed("Am"), kCommonTime));
    CHECK(section.slots[1] == ChordSlot{.chord = chordNamed("Am"), .lengthBeats = kCommonTimeBarBeats});
}

TEST_CASE("typing a rest over a chord leaves N.C. of the same length", "[chord-text]")
{
    auto section = fourChords();
    CHECK(applyTyping(section, 1, std::nullopt, kCommonTime));
    CHECK(section.slots[1] == noChord(kCommonTimeBarBeats));
}

TEST_CASE("typing on the add block button appends one bar", "[chord-text]")
{
    auto section = fourChords();
    CHECK(applyTyping(section, 4, chordNamed("Am"), kCommonTime));
    CHECK(section.slots.back() == ChordSlot{.chord = chordNamed("Am"), .lengthBeats = kCommonTimeBarBeats});

    CHECK(applyTyping(section, 5, std::nullopt, kCommonTime));
    CHECK(section.slots.back() == noChord(kCommonTimeBarBeats));
    CHECK(section.slots.size() == 6);
}

TEST_CASE("typing on the add block button of a full section changes nothing", "[chord-text]")
{
    auto section = fullSection();
    CHECK_FALSE(applyTyping(section, kMaxSlotsPerSection, chordNamed("Am"), kCommonTime));
    CHECK(section.slots.size() == kMaxSlotsPerSection);
}

TEST_CASE("typing a chord with too many notes changes nothing", "[chord-text]")
{
    const progression::Chord tooManyNotes{.midiNotes = std::vector(kMaxChordNotes + 1, kClusterLow)};
    auto section = fourChords();

    CHECK_FALSE(applyTyping(section, 1, tooManyNotes, kCommonTime));
    CHECK_FALSE(applyTyping(section, 4, tooManyNotes, kCommonTime));
    CHECK(section == fourChords());
}

TEST_CASE("lengths read as bars and beats", "[chord-text]")
{
    CHECK(lengthLabel(1.0, kCommonTimeBarBeats) == "1 beat");
    CHECK(lengthLabel(2.0, kCommonTimeBarBeats) == "2 beats");
    CHECK(lengthLabel(0.5, kCommonTimeBarBeats) == "0.5 beats");
    CHECK(lengthLabel(4.0, kCommonTimeBarBeats) == "1 bar");
    CHECK(lengthLabel(8.0, kCommonTimeBarBeats) == "2 bars");
    CHECK(lengthLabel(9.0, kCommonTimeBarBeats) == "2 bars + 1 beat");
    CHECK(lengthLabel(4.25, kCommonTimeBarBeats) == "1 bar + 0.25 beats");
    CHECK(lengthLabel(3.0, 3.0) == "1 bar");
}

TEST_CASE("lengths off the grid read to two decimals", "[chord-text]")
{
    CHECK(lengthLabel(1.0 / 3.0, kCommonTimeBarBeats) == "0.33 beats");
    CHECK(lengthLabel(kCommonTimeBarBeats + 2.0 / 3.0, kCommonTimeBarBeats) == "1 bar + 0.67 beats");
    CHECK(lengthLabel(0.999, kCommonTimeBarBeats) == "1 beat");
    CHECK(lengthLabel(2 * kCommonTimeBarBeats - 0.001, kCommonTimeBarBeats) == "2 bars");
}

TEST_CASE("chord names are joined by spaces with rests as N.C.", "[chord-text]")
{
    const auto texts = amRestAndF();
    const std::vector<std::size_t> everySlot{0, 1, 2};

    CHECK(chordNamesText(texts, everySlot) == "Am N.C. F");
}
