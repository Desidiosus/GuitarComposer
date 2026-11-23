// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiImport.h"

#include "engine/analysis/ChordGrouping.h"
#include "engine/sketch/Import.h"
#include "engine/sketch/SketchChord.h"

#include <algorithm>
#include <format>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr auto kImportedSectionName = "Imported";

sketch::TimedSketchChord played(const analysis::DetectedChord& detected)
{
    return {.startBeats = detected.startBeats,
            .lengthBeats = detected.lengthBeats,
            .chord = {.midiNotes = detected.notes, .shape = std::nullopt, .name = detected.name.chord}};
}

analysis::Meter withStartingSignature(analysis::Meter meter)
{
    if (meter.changes.empty() || meter.changes.front().startBeats > 0.0)
    {
        meter.changes.insert(meter.changes.begin(), analysis::TimeSignature{});
    }
    return meter;
}

} // namespace

ImportedSlots importedSlots(const MidiFileContents& contents, const double gridStepBeats, const std::size_t room,
                            const theory::Catalogue& catalogue, const theory::DisplayOptions& options,
                            const guitar::Setup& setup)
{
    if (contents.tracks.empty())
    {
        return {};
    }
    const auto& events = contents.tracks[busiestTrack(contents)].events;
    const auto chords = analysis::detectChords(events, catalogue, options).chords | std::views::transform(played) |
                        std::ranges::to<std::vector>();
    auto slots = sketch::slotsFrom(chords, gridStepBeats, contents.meter);
    const std::size_t kept = std::min(slots.size(), room);
    const std::size_t leftOut = slots.size() - kept;
    slots.resize(kept);
    for (auto& slot : slots)
    {
        if (slot.chord)
        {
            slot.chord = sketch::chordFromPlayed(*slot.chord->name, slot.chord->midiNotes, catalogue, setup);
        }
    }
    return {.slots = std::move(slots), .leftOut = leftOut, .meter = contents.meter};
}

std::string sectionNameFor(const juce::File& file)
{
    auto name = sketch::sectionNameFrom(file.getFileNameWithoutExtension().toStdString());
    return name.empty() ? kImportedSectionName : name;
}

std::optional<analysis::Meter> sectionMeterFor(const analysis::Meter& fileMeter, const analysis::Meter& songMeter)
{
    if (fileMeter.changes.empty() || !sketch::isValidSectionMeter(fileMeter) ||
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

} // namespace guitarcomposer::plugin
