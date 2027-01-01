// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/guitar/FretboardNotes.h"

#include "engine/text/Join.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/pitch/Arithmetic.h"
#include "engine/theory/pitch/Pitch.h"
#include "engine/theory/scales/Degrees.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

theory::Note spelled(const std::int32_t pitchClass, const std::optional<theory::Scale>& scale)
{
    return theory::spell(pitchClass, theory::SpellingContext{.key = scale});
}

std::string pitchName(const std::int32_t midi, const std::optional<theory::Scale>& scale,
                      const theory::DisplayOptions& display)
{
    const auto pitch = theory::Pitch::fromMidi(midi, spelled(theory::pitchClassOf(midi), scale));
    return theory::formatPitch(pitch, display.accidentals, display.octaves);
}

bool soundsOn(const FretboardChord& chord, const std::int32_t string)
{
    const auto& shape = chord.shape;
    return shape && string < shape->stringCount() && shape->sounds(string);
}

bool isPlayedAt(const FretboardChord& chord, const std::int32_t string, const std::int32_t fretFromCapo)
{
    return soundsOn(chord, string) && chord.shape->fretOn(string) == fretFromCapo;
}

std::int32_t guitarStringNumber(const guitar::Tuning& tuning, const std::int32_t string)
{
    return tuning.stringCount() - string;
}

std::string stringName(const guitar::Tuning& tuning, const std::int32_t string,
                       const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display)
{
    const auto nameOf = [&](const std::int32_t index)
    { return noteLabel(theory::pitchClassOf(tuning.openMidi(index)), scale, display); };
    const auto name = nameOf(string);
    const auto sharesName = [&](const std::int32_t index) { return nameOf(index) == name; };
    const auto lower = std::ranges::count_if(std::views::iota(0, string), sharesName);
    const auto higher = std::ranges::count_if(std::views::iota(string + 1, tuning.stringCount()), sharesName);
    if (lower == 0 && higher == 0)
    {
        return name + " string";
    }
    if (lower == 0)
    {
        return "low " + name + " string";
    }
    if (higher == 0)
    {
        return "high " + name + " string";
    }
    if (lower == 1 && higher == 1)
    {
        return "middle " + name + " string";
    }
    return "string " + std::to_string(guitarStringNumber(tuning, string)) + " (" + name + ")";
}

std::string countWord(const std::size_t count)
{
    static constexpr std::array kWords{"no", "one", "two", "three", "four", "five", "six", "seven", "eight"};
    return count < kWords.size() ? kWords[count] : std::to_string(count);
}

std::string capitalised(std::string text)
{
    text.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(text.front())));
    return text;
}

std::string conflictingNoteNames(const std::vector<std::int32_t>& notes, const std::optional<theory::Scale>& scale,
                                 const theory::DisplayOptions& display)
{
    const auto first = pitchName(notes.front(), scale, display);
    if (notes.size() > 1 && notes.front() == notes.back())
    {
        return capitalised(countWord(notes.size())) + " " + first + " notes";
    }
    return text::listed(
        notes | std::views::transform([&](const std::int32_t note) { return pitchName(note, scale, display); }) |
        std::ranges::to<std::vector>());
}

std::string conflictText(const guitar::StringConflict& conflict, const guitar::Tuning& tuning,
                         const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display)
{
    const auto notes = conflictingNoteNames(conflict.notes, scale, display);
    if (conflict.strings.empty())
    {
        return notes + " can't be played on any string";
    }
    if (conflict.strings.size() == 1)
    {
        return notes + " can only be played on the " + stringName(tuning, conflict.strings.front(), scale, display);
    }
    return notes + " can only be played on " + countWord(conflict.strings.size()) + " strings";
}

std::string problemText(const guitar::NoPlacement& problem, const guitar::Tuning& tuning,
                        const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display)
{
    switch (problem.problem)
    {
    case guitar::PlacementProblem::TooLow:
        return pitchName(problem.outOfRangeNote, scale, display) +
               " is lower than the lowest string, so this chord can't be changed here.";
    case guitar::PlacementProblem::TooHigh:
        return pitchName(problem.outOfRangeNote, scale, display) +
               " is higher than the last fret, so this chord can't be changed here.";
    case guitar::PlacementProblem::TooManyNotes:
        return "This chord has more notes than the guitar has strings, so it can't be changed here.";
    case guitar::PlacementProblem::SameString:
        return conflictText(problem.conflict, tuning, scale, display) + ", so this chord can't be changed here.";
    }
    return {};
}

std::string moveText(const FretboardChord& chord, const FretClick& click, const std::optional<theory::Scale>& scale,
                     const theory::DisplayOptions& display)
{
    const auto replaced = click.midi - click.fret + chord.shape->fretOn(click.string);
    const bool sameNote = theory::pitchClassOf(replaced) == theory::pitchClassOf(click.midi);
    const auto name = [&](const std::int32_t midi)
    {
        return sameNote ? pitchName(midi, scale, display)
                        : theory::formatNote(spelled(theory::pitchClassOf(midi), scale), display.accidentals);
    };
    return name(click.midi) + " instead of " + name(replaced);
}

} // namespace

NoteRole noteRole(const std::int32_t pitchClass, const std::optional<theory::Scale>& scale)
{
    if (!scale)
    {
        return NoteRole::Plain;
    }
    if (scale->degreeOf(pitchClass) == theory::kTonic)
    {
        return NoteRole::Root;
    }
    return scale->contains(pitchClass) ? NoteRole::InScale : NoteRole::Outside;
}

std::string noteLabel(const std::int32_t pitchClass, const std::optional<theory::Scale>& scale,
                      const theory::DisplayOptions& display)
{
    return theory::formatNote(spelled(pitchClass, scale), display.accidentals);
}

std::optional<std::int32_t> octaveNumber(const std::int32_t midi, const std::optional<theory::Scale>& scale)
{
    const auto note = spelled(theory::pitchClassOf(midi), scale);
    if (note != theory::Note(theory::Letter::C, theory::kNatural))
    {
        return std::nullopt;
    }
    return theory::Pitch::fromMidi(midi, note).octave();
}

std::string noteHint(const guitar::Tuning& tuning, const std::int32_t string, const std::int32_t fretFromNut,
                     const std::int32_t midi, const std::optional<theory::Scale>& scale,
                     const theory::DisplayOptions& display)
{
    const auto fret = fretFromNut == 0 ? std::string("open") : "fret " + std::to_string(fretFromNut);
    return pitchName(midi, scale, display) + ", " + stringName(tuning, string, scale, display) + ", " + fret;
}

FretboardChord fretboardChordOf(const progression::Chord& chord, const guitar::Profile& fretboard)
{
    const auto shape = progression::displayedShape(chord, fretboard);
    return FretboardChord{.midiNotes = chord.midiNotes,
                          .shape = shape ? std::optional(*shape) : std::nullopt,
                          .problem = shape ? std::nullopt : std::optional(shape.error())};
}

CellFill cellFill(const std::optional<FretboardChord>& chord, const std::int32_t string,
                  const std::int32_t fretFromCapo, const std::int32_t midi,
                  const std::optional<std::int32_t> hoveredMidi)
{
    if (chord && isPlayedAt(*chord, string, fretFromCapo))
    {
        return CellFill::Played;
    }
    if (hoveredMidi == midi)
    {
        return CellFill::Hovered;
    }
    if (chord && std::ranges::contains(chord->midiNotes, midi))
    {
        return CellFill::ChordPitch;
    }
    return CellFill::None;
}

FretEdit fretEditAt(const std::optional<FretboardChord>& chord, const std::int32_t string,
                    const std::int32_t fretFromCapo)
{
    if (!chord)
    {
        return FretEdit::None;
    }
    if (chord->midiNotes.empty())
    {
        return FretEdit::Add;
    }
    if (!chord->shape)
    {
        return FretEdit::None;
    }
    if (isPlayedAt(*chord, string, fretFromCapo))
    {
        return FretEdit::Remove;
    }
    return soundsOn(*chord, string) ? FretEdit::Move : FretEdit::Add;
}

std::string editHint(const FretboardChord& chord, const FretClick& click, const std::string_view noteText,
                     const std::string_view clickName, const guitar::Tuning& tuning,
                     const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display)
{
    const auto lead = std::string(noteText) + ". " + std::string(clickName);
    switch (fretEditAt(chord, click.string, click.fret))
    {
    case FretEdit::Move:
        return lead + " to play " + moveText(chord, click, scale, display) + " in the chord.";
    case FretEdit::Add:
        return chord.midiNotes.empty() ? lead + " to start a chord with it." : lead + " to add it to the chord.";
    case FretEdit::Remove:
        return lead + " to remove it from the chord.";
    case FretEdit::None:
        break;
    }
    if (chord.problem)
    {
        return std::string(noteText) + ". " + problemText(*chord.problem, tuning, scale, display);
    }
    return std::string(noteText);
}

} // namespace guitarcomposer::plugin
