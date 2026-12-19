// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MidiImporter.h"

#include "engine/sketch/Sketch.h"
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
constexpr auto kNoRoomForSection = "There's no room for another section.";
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
    leaveFocusAlone(trackMenu_, TabStop::Keep);
}

void MidiImporter::importChosenTrack(const juce::File& file, TrackImport import)
{
    auto contents = readMidiFile(file);
    if (!contents)
    {
        callbacks_.problemFound(contents.error());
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
                                                         const std::size_t room)
{
    const auto grid = processor_.userSettings().read([](const UserSettings& stored) { return stored.chordRow.grid; });
    auto imported = importedSlots(contents, track, gridStepBeats(grid), room, embeddedCatalogue(),
                                  processor_.displayOptions(), processor_.guitarSetup());
    if (imported.slots.empty())
    {
        callbacks_.problemFound(kNoChordsInFile);
        return std::nullopt;
    }
    return imported;
}

void MidiImporter::importAsSection(const juce::File& file)
{
    callbacks_.importStarted();
    if (sketch::isFull(*processor_.sketch()))
    {
        callbacks_.problemFound(kNoRoomForSection);
        return;
    }
    importChosenTrack(file, [this, file](const MidiFileContents& contents, const TrackChoice track)
                      { addImportedSection(file, contents, track); });
}

void MidiImporter::addImportedSection(const juce::File& file, const MidiFileContents& contents, const TrackChoice track)
{
    const auto imported = slotsToImport(contents, track, sketch::kMaxSlotsPerSection);
    if (!imported)
    {
        return;
    }
    sketch::Section section{.name = sectionNameFor(file),
                            .meter = sectionMeterFor(imported->meter, processor_.songMeter())};
    sketch::insertSlots(section, 0, imported->slots);
    callbacks_.sectionImported(section, imported->leftOut);
}

void MidiImporter::importIntoRow(const juce::File& file, const std::size_t boundary)
{
    callbacks_.importStarted();
    if (callbacks_.roomInOpenSection() == 0)
    {
        callbacks_.problemFound(kSectionFull);
        return;
    }
    importChosenTrack(file, [this, boundary](const MidiFileContents& contents, const TrackChoice track)
                      { insertImported(boundary, contents, track); });
}

void MidiImporter::insertImported(const std::size_t boundary, const MidiFileContents& contents, const TrackChoice track)
{
    const auto imported = slotsToImport(contents, track, callbacks_.roomInOpenSection());
    if (!imported)
    {
        return;
    }
    callbacks_.chordsImported(boundary, imported->slots, imported->leftOut);
}

void MidiImporter::dismissQuestion()
{
    trackQuestion_.close();
}

} // namespace guitarcomposer::plugin
