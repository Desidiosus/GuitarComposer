// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiImport.h"

#include "engine/analysis/ChordGrouping.h"
#include "engine/progression/Chord.h"
#include "engine/progression/Import.h"
#include "engine/progression/Slots.h"

#include <format>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr auto kImportedSectionName = "Imported";

progression::ImportedChord importedChord(const analysis::DetectedChord& detected)
{
    return {.startBeats = detected.startBeats,
            .lengthBeats = detected.lengthBeats,
            .chord = {.midiNotes = detected.notes, .shape = std::nullopt, .name = detected.name.chord}};
}

theory::Meter withStartingSignature(theory::Meter meter)
{
    if (meter.changes.empty() || meter.changes.front().startBeats > 0.0)
    {
        meter.changes.insert(meter.changes.begin(), theory::TimeSignature{});
    }
    return meter;
}

} // namespace

ImportedSlots importedSlots(const MidiFileContents& contents, const TrackChoice track, const double gridStepBeats,
                            const double maxBeats, const theory::Catalogue& catalogue,
                            const theory::DisplayOptions& options, const guitar::VoicingSetup& setup)
{
    const auto events = chosenEvents(contents, track);
    const auto chords =
        analysis::detectChords(events, contents.meter, analysis::DetectionMode::Complex, catalogue, options).chords |
        std::views::transform(importedChord) | std::ranges::to<std::vector>();
    auto slots = progression::slotsFrom(chords, gridStepBeats, contents.meter);
    const std::size_t kept = progression::slotCountWithin(slots, maxBeats);
    const std::size_t leftOut = slots.size() - kept;
    slots.resize(kept);
    for (auto& slot : slots)
    {
        if (slot.chord)
        {
            slot.chord = progression::chordFromPlayed(*slot.chord->name, slot.chord->midiNotes, catalogue, setup);
        }
    }
    return {.slots = std::move(slots), .leftOut = leftOut};
}

std::string sectionNameFor(const juce::File& file)
{
    auto name = session::sectionNameFrom(file.getFileNameWithoutExtension().toStdString());
    return name.empty() ? kImportedSectionName : name;
}

std::optional<theory::Meter> sectionMeterFor(const theory::Meter& fileMeter, const theory::Meter& songMeter)
{
    if (fileMeter.changes.empty() || !session::isValidSectionMeter(fileMeter) ||
        withStartingSignature(fileMeter) == withStartingSignature(songMeter))
    {
        return std::nullopt;
    }
    return fileMeter;
}

juce::String leftOutMessage(const std::size_t leftOut)
{
    if (leftOut == 1)
    {
        return "The section is full, so the last chord or rest was left out.";
    }
    return std::format("The section is full, so the last {} chords and rests were left out.", leftOut);
}

juce::String leftOutChordsMessage(const std::size_t leftOutChordCount)
{
    if (leftOutChordCount == 1)
    {
        return "The section is full, so the last chord was left out.";
    }
    return std::format("The section is full, so the last {} chords were left out.", leftOutChordCount);
}

} // namespace guitarcomposer::plugin
