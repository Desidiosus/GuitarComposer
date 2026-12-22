// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "plugin/PluginProcessor.h"
#include "plugin/chords/ChordRowLayout.h"
#include "plugin/midi/MidiImport.h"
#include "plugin/ui/components/ConfirmPopup.h"
#include "plugin/ui/components/ValueMenu.h"

#include <cstddef>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

class MidiImporter
{
  public:
    struct Callbacks
    {
        std::function<void()> importStarted;
        std::function<void(const juce::String& message)> problemFound;
        std::function<std::size_t()> freeSlotsInOpenSection;
        std::function<void(const session::Section& section, std::size_t leftOut)> sectionImported;
        std::function<void(RowDrop drop, const std::vector<progression::ChordSlot>& slots, std::size_t leftOut)>
            chordsImported;
    };

    MidiImporter(GuitarComposerProcessor& processor, juce::Component& popupAnchor, Callbacks callbacks);

    void importAsSection(const juce::File& file);
    void importIntoRow(const juce::File& file, RowDrop drop);
    void dismissQuestion();

  private:
    using TrackImport = std::function<void(const MidiFileContents&, TrackChoice)>;

    void importChosenTrack(const juce::File& file, TrackImport import);
    void askForTrack(MidiFileContents contents, TrackImport import);
    [[nodiscard]] std::optional<ImportedSlots> slotsToImport(const MidiFileContents& contents, TrackChoice track,
                                                             std::size_t maxSlots);
    void addImportedSection(const juce::File& file, const MidiFileContents& contents, TrackChoice track);
    void insertImported(RowDrop drop, const MidiFileContents& contents, TrackChoice track);

    GuitarComposerProcessor& processor_;
    juce::Component& popupAnchor_;
    Callbacks callbacks_;
    ValueMenu<TrackChoice> trackMenu_;
    ConfirmPopup trackQuestion_;
};

} // namespace guitarcomposer::plugin
