// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MidiImporter.h"

#include "engine/progression/Slots.h"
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
constexpr auto kSectionFull = "The section is full, so nothing was added.";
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
                        [this, contents = std::move(contents), import = std::move(import)]
                        {
                            if (const auto choice = trackMenu_.selectedValue())
                            {
                                import(contents, *choice);
                            }
                        });
}

std::optional<ImportedSlots> MidiImporter::slotsToImport(const MidiFileContents& contents, const TrackChoice track,
                                                         const double maxBeats)
{
    const auto grid = processor_.userSettings().read([](const UserSettings& stored) { return stored.chordRow.grid; });
    auto imported = importedSlots(contents, track, gridStepBeats(grid), maxBeats, embeddedCatalogue(),
                                  processor_.displayOptions(), processor_.guitarSetup());
    if (imported.slots.empty())
    {
        callbacks_.onProblem(imported.leftOut > 0 ? kSectionFull : kNoChordsInFile);
        return std::nullopt;
    }
    return imported;
}

void MidiImporter::importAsSection(const juce::File& file)
{
    callbacks_.onImportStart();
    if (session::isFull(*processor_.session()))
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
    session::Section section{.name = sectionNameFor(file), .meter = sectionMeterFor(contents.meter, songMeter)};
    const auto imported = slotsToImport(contents, track, progression::maxLengthInBeats(section, songMeter));
    if (!imported)
    {
        return;
    }
    section.slots = imported->slots;
    callbacks_.onSectionImport(section, imported->leftOut);
}

void MidiImporter::importIntoRow(const juce::File& file, const RowDrop drop)
{
    callbacks_.onImportStart();
    if (callbacks_.beatsLeftInCurrentSection() <= 0.0)
    {
        callbacks_.onProblem(kSectionFull);
        return;
    }
    importChosenTrack(file, [this, drop](const MidiFileContents& contents, const TrackChoice track)
                      { insertImported(drop, contents, track); });
}

void MidiImporter::insertImported(const RowDrop drop, const MidiFileContents& contents, const TrackChoice track)
{
    const auto imported = slotsToImport(contents, track, callbacks_.beatsLeftInCurrentSection());
    if (!imported)
    {
        return;
    }
    callbacks_.onChordsImport(drop, imported->slots, imported->leftOut);
}

void MidiImporter::dismissQuestion()
{
    trackQuestion_.close();
}

} // namespace guitarcomposer::plugin
