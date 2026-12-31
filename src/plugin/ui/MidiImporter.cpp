// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MidiImporter.h"

#include "engine/session/Session.h"
#include "plugin/EmbeddedData.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/ui/Theme.h"

#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kNoChordsInFile = "This file has no chords to import.";
constexpr auto kSessionFull = "The session is full, so no section was added.";
constexpr auto kWhichTrack = "This file has several tracks. Which one has the chords?";
constexpr auto kImportAction = "Import";

std::vector<ValueMenu<TrackChoice>::Entry> trackEntries(const MidiFileContents& contents)
{
    return trackOptions(contents) |
           std::views::transform(
               [](TrackOption option)
               { return ValueMenu<TrackChoice>::Entry{.value = option.track, .label = std::move(option.label)}; }) |
           std::ranges::to<std::vector>();
}

} // namespace

MidiImporter::MidiImporter(GuitarComposerProcessor& processor, juce::Component& popupAnchor, Callbacks callbacks)
    : processor_(processor), popupAnchor_(popupAnchor), callbacks_(std::move(callbacks))
{
    disableClickFocus(trackMenu_, TabStop::Keep);
}

void MidiImporter::importChosenTrack(const juce::File& file, TrackImport import)
{
    auto contents = readMidiFile(file);
    if (!contents)
    {
        callbacks_.onProblem(contents.error());
        return;
    }
    if (contents->tracks.size() == 1)
    {
        import(*contents, 0);
        return;
    }
    askForTrack(std::move(*contents), std::move(import));
}

void MidiImporter::askForTrack(MidiFileContents contents, TrackImport import)
{
    trackMenu_.setItems(trackEntries(contents));
    trackMenu_.setValue(busiestTrack(contents));
    trackQuestion_.show(popupAnchor_, {.message = kWhichTrack, .action = kImportAction, .choice = &trackMenu_},
                        [this, midi = std::move(contents), importTrack = std::move(import)]
                        {
                            if (const auto choice = trackMenu_.selectedValue())
                            {
                                importTrack(midi, *choice);
                            }
                        });
}

std::vector<progression::ChordSlot> MidiImporter::readSlotsOrReportProblem(const MidiFileContents& contents,
                                                                           const TrackChoice track)
{
    const auto grid = processor_.userSettings().read([](const UserSettings& stored) { return stored.chordRow.grid; });
    auto slots = importedSlots(contents, track, gridStepBeats(grid), embeddedCatalogue(), processor_.displayOptions(),
                               processor_.guitarSetup());
    if (slots.empty())
    {
        callbacks_.onProblem(kNoChordsInFile);
    }
    return slots;
}

void MidiImporter::importAsSection(const juce::File& file)
{
    callbacks_.onImportStart();
    if (processor_.store().read([](const ProjectState& project) { return session::isFull(project.history.session()); }))
    {
        callbacks_.onProblem(kSessionFull);
        return;
    }
    importChosenTrack(file, [this, file](const MidiFileContents& contents, const TrackChoice track)
                      { addImportedSection(file, contents, track); });
}

void MidiImporter::addImportedSection(const juce::File& file, const MidiFileContents& contents, const TrackChoice track)
{
    const auto songMeter = processor_.songMeter();
    const session::Section section{.name = sectionNameFor(file), .meter = sectionMeterFor(contents.meter, songMeter)};
    auto slots = readSlotsOrReportProblem(contents, track);
    if (slots.empty())
    {
        return;
    }
    const auto result = progression::applyEdit(section, progression::InsertSlots{.slots = std::move(slots)}, songMeter);
    if (result.outcome == progression::EditOutcome::Rejected)
    {
        callbacks_.onProblem(kSectionFullMessage);
        return;
    }
    callbacks_.onSectionImport(result.section, result.changes);
}

void MidiImporter::importIntoRow(const juce::File& file, const RowDrop drop)
{
    callbacks_.onImportStart();
    if (callbacks_.isCurrentSectionFull())
    {
        callbacks_.onProblem(kSectionFullMessage);
        return;
    }
    importChosenTrack(file, [this, drop](const MidiFileContents& contents, const TrackChoice track)
                      { insertImported(drop, contents, track); });
}

void MidiImporter::insertImported(const RowDrop drop, const MidiFileContents& contents, const TrackChoice track)
{
    auto slots = readSlotsOrReportProblem(contents, track);
    if (slots.empty())
    {
        return;
    }
    callbacks_.onChordsImport({.slots = std::move(slots), .target = insertPointOf(drop)});
}

void MidiImporter::dismissQuestion()
{
    trackQuestion_.close();
}

} // namespace guitarcomposer::plugin
