// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordText.h"

#include "engine/text/Characters.h"
#include "engine/text/Search.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/harmony/Roman.h"
#include "engine/theory/pitch/PitchClassSet.h"
#include "engine/theory/time/Beats.h"
#include "plugin/chords/ScaleChips.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kMissingRootMessage = "Start the chord with a note, like A or F♯.";
constexpr std::string_view kNotAChordMessage = "This isn't a chord name.";
constexpr std::string_view kTooManyNotesMessage = "This chord has too many notes to play.";
constexpr std::string_view kEllipsis = "…";
constexpr std::array<std::string_view, 2> kRestSpellings{"N.C.", "NC"};
constexpr double kLabelStepsPerBeat = 100.0;

bool isTypingRest(const std::string_view text)
{
    return std::ranges::any_of(kRestSpellings, [text](const std::string_view rest) { return rest.starts_with(text); });
}

std::size_t bytesOfCharacters(const std::string_view text, const std::size_t characters)
{
    std::size_t counted = 0;
    for (std::size_t byte = 0; byte < text.size(); ++byte)
    {
        if (!text::isContinuationByte(text[byte]) && counted++ == characters)
        {
            return byte;
        }
    }
    return text.size();
}

double roundedForLabel(const double beats)
{
    return std::round(beats * kLabelStepsPerBeat) / kLabelStepsPerBeat;
}

std::string countOf(const double amount, const std::string_view unit)
{
    const bool one = std::abs(amount - 1.0) < theory::kBeatTolerance;
    return std::format("{} {}{}", amount, unit, one ? "" : "s");
}

theory::NumeralText slotNumeral(const std::optional<theory::Chord>& displayedName,
                                const std::optional<theory::Scale>& chordScale, const theory::Catalogue& catalogue,
                                const theory::DisplayOptions& options)
{
    // A single pitch has no chord quality to number.
    if (!displayedName || !chordScale || displayedName->pitchClasses().size() < theory::kFewestChordPitchClasses)
    {
        return {};
    }
    return theory::romanNumeral(*displayedName, *chordScale, catalogue, options).parts;
}

ScaleFit scaleFitOfSlot(const progression::ChordSlot& slot, const std::optional<theory::Scale>& scale)
{
    if (!slot.chord || !scale)
    {
        return ScaleFit::Inside;
    }
    return scaleFitOf(theory::PitchClassSet::of(slot.chord->midiNotes), *scale);
}

std::optional<theory::Chord> displayedNameOf(const std::optional<progression::Chord>& chord,
                                             const std::optional<theory::Scale>& scale,
                                             const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    return chord ? progression::displayedName(*chord, scale, catalogue, options) : std::nullopt;
}

} // namespace

std::string slotLabel(const progression::ChordSlot& slot, const std::optional<theory::Chord>& displayedName,
                      const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    if (!slot.chord)
    {
        return std::string(kRestLabel);
    }
    if (!displayedName)
    {
        return {};
    }
    const auto name = theory::describeChord(*displayedName, catalogue, options);
    if (name.rule != theory::NameRule::SingleNote)
    {
        return name.text;
    }
    const bool unison = theory::NoteInput::fromMidi(slot.chord->midiNotes).pitchCount == 1;
    return name.text + (unison ? " unison" : " octave");
}

SlotText slotText(const progression::ChordSlot& slot, const std::optional<theory::Scale>& scale,
                  const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto displayedName = displayedNameOf(slot.chord, scale, catalogue, options);
    const auto chordScale = chordScaleIn(scale, catalogue);
    return {.label = slotLabel(slot, displayedName, catalogue, options),
            .numeral = slotNumeral(displayedName, chordScale, catalogue, options),
            .fit = scaleFitOfSlot(slot, scale)};
}

TypingOutcome readTyping(const std::string_view typed, const std::optional<progression::Chord>& replacedChord,
                         const std::optional<theory::Scale>& scale, const theory::Catalogue& catalogue,
                         const theory::DisplayOptions& options, const guitar::VoicingSetup& setup)
{
    const auto text = text::trimmed(typed);
    if (text.empty())
    {
        return TypedRest{};
    }
    const auto parsed = theory::parseChord(text);
    if (parsed && std::holds_alternative<theory::NoChord>(*parsed))
    {
        return TypedRest{};
    }
    const auto displayedName = displayedNameOf(replacedChord, scale, catalogue, options);
    if (text == slotLabel({.chord = replacedChord}, displayedName, catalogue, options))
    {
        return TypedUnchanged{};
    }
    if (!parsed)
    {
        return TypingProblem{typingProblemMessage(text, parsed.error())};
    }
    const auto& typedName = std::get<theory::Chord>(*parsed);
    if (typedName == displayedName)
    {
        return TypedUnchanged{};
    }
    auto typedChord = progression::chordFromName(typedName, catalogue, setup);
    if (!progression::hasPlayableNotes(typedChord))
    {
        return TypingProblem{std::string(kTooManyNotesMessage)};
    }
    return typedChord;
}

std::optional<std::string> typingStartProblem(const std::string_view typed)
{
    const auto text = text::trimmed(typed);
    if (text.empty() || isTypingRest(text))
    {
        return std::nullopt;
    }
    if (const auto parsed = theory::parseChord(text); !parsed && parsed.error().position == 0)
    {
        return std::string(kMissingRootMessage);
    }
    return std::nullopt;
}

std::string typingProblemMessage(const std::string_view typed, const theory::ParseError& error)
{
    if (error.position == 0)
    {
        return std::string(kMissingRootMessage);
    }
    if (error.position >= typed.size())
    {
        return std::string(kNotAChordMessage);
    }
    const auto unread = typed.substr(error.position);
    const auto quotedBytes = bytesOfCharacters(unread, kMaxQuotedCharacters);
    const auto ellipsis = quotedBytes < unread.size() ? kEllipsis : std::string_view{};
    return std::format("Can't read {}{} in this chord.", unread.substr(0, quotedBytes), ellipsis);
}

progression::SectionEdit editFromTyping(const session::Section& section, const std::size_t index,
                                        std::optional<progression::Chord> chord)
{
    if (index < section.slots.size())
    {
        return progression::ReplaceChord{.index = index, .chord = std::move(chord)};
    }
    return progression::InsertBar{.index = index, .chord = std::move(chord)};
}

std::string chordNamesText(const std::span<const SlotText> texts, const std::span<const std::size_t> indices)
{
    std::string names;
    for (const auto index : indices)
    {
        if (!names.empty())
        {
            names += ' ';
        }
        names += texts[index].label;
    }
    return names;
}

std::string lengthLabel(const double lengthBeats, const double barBeats)
{
    const double roundedBeats = roundedForLabel(lengthBeats);
    const auto bars = static_cast<std::int32_t>(theory::floorSteps(roundedBeats, barBeats));
    const double beats = roundedForLabel(roundedBeats - bars * barBeats);
    const bool hasBeats = beats > theory::kBeatTolerance;
    if (bars == 0)
    {
        return countOf(beats, "beat");
    }
    const auto barText = countOf(bars, "bar");
    return hasBeats ? barText + " + " + countOf(beats, "beat") : barText;
}

} // namespace guitarcomposer::plugin
