// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/FretboardNotes.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Degrees.h"
#include "engine/theory/Pitch.h"
#include "engine/theory/Spelling.h"

#include <algorithm>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

std::int32_t pitchClassOf(const std::int32_t midi)
{
    return theory::positiveModulo(midi, theory::kSemitonesPerOctave);
}

theory::Note spelled(const std::int32_t pitchClass, const std::optional<theory::Scale>& scale,
                     const theory::DisplayOptions& display)
{
    return theory::spell(pitchClass, theory::SpellingContext{.key = scale}, display.spelling);
}

std::int32_t guitarStringNumber(const guitar::Tuning& tuning, const std::int32_t string)
{
    return tuning.stringCount() - string;
}

std::string stringName(const guitar::Tuning& tuning, const std::int32_t string,
                       const std::optional<theory::Scale>& scale, const theory::DisplayOptions& display)
{
    const auto nameOf = [&](const std::int32_t index)
    { return noteLabel(pitchClassOf(tuning.openMidi(index)), scale, display); };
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

} // namespace

NoteRole noteRole(const std::int32_t pitchClass, const std::optional<theory::Scale>& scale, const bool inChord)
{
    if (inChord)
    {
        return NoteRole::Chord;
    }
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
    return theory::formatNote(spelled(pitchClass, scale, display), display.accidentals);
}

std::string noteHint(const guitar::Tuning& tuning, const std::int32_t string, const std::int32_t boardFret,
                     const std::int32_t midi, const std::optional<theory::Scale>& scale,
                     const theory::DisplayOptions& display)
{
    const auto pitch = theory::Pitch::fromMidi(midi, spelled(pitchClassOf(midi), scale, display));
    const auto fret = boardFret == 0 ? std::string("open") : "fret " + std::to_string(boardFret);
    return theory::formatPitch(pitch, display.accidentals, display.octaves) + ", " +
           stringName(tuning, string, scale, display) + ", " + fret;
}

std::vector<const guitar::Tuning*> menuTunings(const guitar::TuningCatalogue& catalogue)
{
    const auto guitarStrings = guitar::standardTuning().stringCount();
    const auto isGuitarTuning = [guitarStrings](const guitar::Tuning& tuning)
    {
        return tuning.stringCount() == guitarStrings && tuning.category != guitar::TuningCategory::Bass &&
               tuning.category != guitar::TuningCategory::Other;
    };
    return catalogue.tunings() | std::views::filter(isGuitarTuning) |
           std::views::transform([](const guitar::Tuning& tuning) { return &tuning; }) | std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::plugin
