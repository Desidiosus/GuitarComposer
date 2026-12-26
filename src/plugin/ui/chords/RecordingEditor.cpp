// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RecordingEditor.h"

#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"

#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kClearRecordingStep = "Clear recording";
constexpr std::string_view kDeleteRecordedChordStep = "Delete recorded chord";
constexpr std::string_view kDeleteRecordedChordsStep = "Delete recorded chords";

} // namespace

RecordingEditor::RecordingEditor(GuitarComposerProcessor& processor, Callbacks callbacks)
    : processor_(processor), callbacks_(std::move(callbacks)), panel_(panelCallbacks())
{
}

RecordPanel& RecordingEditor::panel()
{
    return panel_;
}

std::optional<progression::Chord> RecordingEditor::hoveredChord() const
{
    const auto hovered = panel_.hoveredChordIndex();
    return hovered ? std::optional(chords_[*hovered].chord) : std::nullopt;
}

void RecordingEditor::setState(const ChordsViewState& state)
{
    ModelInput modelInput{.notes = processor_.recordedNotesWithCurrentTake(),
                          .songMeter = state.songMeter,
                          .scale = state.scale,
                          .chordNames = state.chordNames,
                          .recording = processor_.isRecording()};
    if (modelInput == modelInput_)
    {
        return;
    }
    const auto hoveredBefore = hoveredChord();
    chords_ = recordedChords(modelInput.notes, modelInput.songMeter, modelInput.scale, embeddedCatalogue(),
                             displayOptionsOf(modelInput.chordNames));
    modelInput_ = std::move(modelInput);
    panel_.setModel({.chords = chords_, .recording = modelInput_->recording});
    if (hoveredChord() != hoveredBefore)
    {
        callbacks_.onHoveredChordChange();
    }
}

RecordPanel::Callbacks RecordingEditor::panelCallbacks()
{
    return {.onPanelChange = callbacks_.onPanelChange,
            .onRecordClick = [this] { toggleRecording(); },
            .onClearClick = [this]
            { edit(kClearRecordingStep, [](std::vector<analysis::NoteEvent>& notes) { notes.clear(); }); },
            .onPlay = [this](const std::size_t chordIndex) { play(chordIndex); },
            .onSelect = callbacks_.onSelect,
            .onHoveredChordChange = callbacks_.onHoveredChordChange,
            .chordForSection = [this](const std::size_t chordIndex)
            { return chordForSection(chords_[chordIndex], embeddedCatalogue(), processor_.guitarSetup()); },
            .onDelete =
                [this](const std::vector<std::size_t>& chordIndices)
            {
                const auto stepName = chordIndices.size() == 1 ? kDeleteRecordedChordStep : kDeleteRecordedChordsStep;
                edit(stepName, [&](std::vector<analysis::NoteEvent>& notes)
                     { notes = withoutChords(notes, chords_, chordIndices); });
            },
            .onDetectScale =
                [this](const std::vector<std::size_t>& chordIndices)
            {
                callbacks_.onDetectScale(
                    chordIndices |
                    std::views::transform([this](const std::size_t index) { return chords_[index].chord; }) |
                    std::ranges::to<std::vector>());
            }};
}

void RecordingEditor::toggleRecording()
{
    if (processor_.isRecording())
    {
        processor_.stopRecording();
    }
    else
    {
        processor_.startRecording();
    }
    callbacks_.onChange();
}

void RecordingEditor::play(const std::size_t chordIndex) const
{
    if (chordIndex < chords_.size())
    {
        processor_.audition(MidiClip{.name = {}, .chords = {chords_[chordIndex].chord.midiNotes}});
    }
}

void RecordingEditor::edit(const std::string_view stepName,
                           const std::function<void(std::vector<analysis::NoteEvent>&)>& change)
{
    callbacks_.onEditStart();
    processor_.editSession(stepName, [&change](session::Session& session) { change(session.recordedNotes); });
    callbacks_.onChange();
}

} // namespace guitarcomposer::plugin
