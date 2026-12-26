// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/progression/Chord.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/time/Meter.h"
#include "plugin/PluginProcessor.h"
#include "plugin/chords/RecordedChords.h"
#include "plugin/ui/chords/ChordsViewState.h"
#include "plugin/ui/chords/RecordPanel.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

class RecordingEditor
{
  public:
    struct Callbacks
    {
        std::function<void()> onEditStart;
        std::function<void()> onChange;
        std::function<void(WorkAreaPanel panel)> onPanelChange;
        std::function<void()> onSelect;
        std::function<void()> onHoveredChordChange;
        std::function<void(std::vector<progression::Chord> chords)> onDetectScale;
    };

    RecordingEditor(GuitarComposerProcessor& processor, Callbacks callbacks);

    [[nodiscard]] RecordPanel& panel();
    [[nodiscard]] std::optional<progression::Chord> hoveredChord() const;

    void setState(const ChordsViewState& state);

  private:
    struct ModelInput
    {
        std::vector<analysis::NoteEvent> notes;
        theory::Meter songMeter;
        std::optional<theory::Scale> scale;
        ChordNameSettings chordNames;
        bool recording = false;
        bool playAsGuitarChords = true;

        bool operator==(const ModelInput&) const = default;
    };

    [[nodiscard]] RecordPanel::Callbacks panelCallbacks();
    [[nodiscard]] progression::Chord chordToPlayAt(std::size_t chordIndex) const;
    void toggleRecording();
    void play(std::size_t chordIndex) const;
    void edit(std::string_view stepName, const std::function<void(std::vector<analysis::NoteEvent>&)>& change);

    GuitarComposerProcessor& processor_;
    Callbacks callbacks_;
    RecordPanel panel_;
    std::optional<ModelInput> modelInput_;
    std::vector<RecordedChord> chords_;
};

} // namespace guitarcomposer::plugin
