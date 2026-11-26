// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/sketch/Sketch.h"
#include "plugin/PluginProcessor.h"
#include "plugin/midi/MidiImport.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/sketch/ChordRowLayout.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/sketch/ScaleRows.h"
#include "plugin/sketch/SectionSelection.h"
#include "plugin/ui/components/ConfirmPopup.h"
#include "plugin/ui/components/ErrorPopup.h"
#include "plugin/ui/fretboard/FretboardView.h"
#include "plugin/ui/sketch/BottomPanel.h"
#include "plugin/ui/sketch/NextChordPopup.h"
#include "plugin/ui/sketch/ScaleBar.h"
#include "plugin/ui/sketch/ScalesPanel.h"
#include "plugin/ui/sketch/SectionEditor.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace guitarcomposer::plugin
{

class SketchView final : public juce::Component, public juce::DragAndDropContainer, juce::ChangeListener
{
  public:
    explicit SketchView(GuitarComposerProcessor& processor);
    ~SketchView() override;

    void undo();
    void redo();

    void resized() override;
    void lookAndFeelChanged() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

  private:
    struct ViewState
    {
        HandSettings hand;
        FretboardSettings fretboard;
        bool leftHanded = false;
        ChordNameSettings chordNames;
        ChordRowSettings chordRow;
        guitar::Profile profile;
        std::shared_ptr<const sketch::Sketch> sketch;
        std::optional<theory::Scale> scale;
        sketch::SectionId open{};
        std::vector<sketch::SectionId> selected;
        std::vector<sketch::SectionId> rankedBy;
        ScaleColour colour = kDefaultScaleColour;
        analysis::Meter songMeter;

        bool operator==(const ViewState&) const = default;
    };

    struct Selection
    {
        sketch::SectionId open{};
        std::optional<std::size_t> slot;

        bool operator==(const Selection&) const = default;
    };

    using CheckedEntry = std::variant<TypingProblem, TypedUnchanged, TypedRest, sketch::SketchChord>;

    void dismissConfirmWithoutSection(const sketch::Sketch& sketch);
    [[nodiscard]] ViewState readViewState() const;
    void refresh();
    void keepSectionChoices(ViewState& state);
    [[nodiscard]] ChordRow::Callbacks chordRowCallbacks();
    [[nodiscard]] SectionTabs::Callbacks tabCallbacks();
    [[nodiscard]] LabelCallbacks labelCallbacks();
    [[nodiscard]] SectionDragButton::Callbacks sectionDragCallbacks();
    [[nodiscard]] PlaybackButtons::Callbacks playbackCallbacks();
    void showPlayback();
    [[nodiscard]] const sketch::Section& sectionOpenIn(const sketch::Sketch& sketch) const;
    void openSection(sketch::SectionId id);
    template <typename Change>
    auto editSectionWithId(std::string_view stepName, sketch::SectionId id, Change&& change) const;
    template <typename Change> auto editSection(std::string_view stepName, Change&& change);
    void addAndOpen(std::string_view stepName, const std::function<std::optional<std::size_t>(sketch::Sketch&)>& add);
    void addSection();
    void renameSection(sketch::SectionId id, const std::string& name);
    void duplicateSection(sketch::SectionId id);
    [[nodiscard]] const sketch::Section* sectionWithId(sketch::SectionId id) const;
    void confirmFor(sketch::SectionId id, Confirmation confirmation, std::function<void()> act);
    void askToClear(sketch::SectionId id);
    void askToDelete(sketch::SectionId id);
    void deleteSection(sketch::SectionId id);
    void travelHistory(const std::function<void()>& travel);
    [[nodiscard]] CheckedEntry checkEntry(const sketch::Sketch& sketch, std::size_t index, const std::string& typed,
                                          const std::string& opened) const;
    [[nodiscard]] static std::optional<std::string> problemIn(const CheckedEntry& entry);
    [[nodiscard]] std::optional<std::string> problemWith(std::size_t index, const std::string& typed,
                                                         const std::string& opened) const;
    [[nodiscard]] std::optional<std::string> type(std::size_t index, const std::string& typed,
                                                  const std::string& opened);
    void audition(std::size_t slot) const;
    void select(std::optional<std::size_t> slot);
    void editNotesAt(const FretClick& click);
    [[nodiscard]] static guitar::Profile boardOf(const ViewState& state);
    [[nodiscard]] const sketch::ChordSlot* selectedSlot(const ViewState& state) const;
    [[nodiscard]] std::optional<SelectedChord> selectedChord(const ViewState& state) const;
    [[nodiscard]] FretboardModel fretboardModel(const ViewState& state) const;
    [[nodiscard]] NextChordPopup::Model nextChordModel(const ViewState& state) const;
    [[nodiscard]] NextChordPopup::Callbacks nextChordCallbacks();
    void setNextChordIdeasOpen(bool open);
    void refreshNextChordIdeas();
    void showSelectedChord();
    [[nodiscard]] static ScaleBar::Model scaleBarModel(const ViewState& state);
    [[nodiscard]] ScaleBar::Callbacks scaleBarCallbacks();
    [[nodiscard]] ChordCards::Callbacks chordCardCallbacks();
    [[nodiscard]] std::optional<theory::Scale> songScaleOf(const sketch::Sketch& sketch) const;
    [[nodiscard]] sketch::SketchChord chipChord(const ScaleChip& chip) const;
    void playChips(std::span<const ScaleChip> chips) const;
    void dropChip(RowDrop drop);
    void startImport();
    [[nodiscard]] std::optional<ImportedSlots> readImport(const juce::File& file, std::size_t room);
    void importAsSection(const juce::File& file);
    void importIntoRow(const juce::File& file, std::size_t boundary);
    void reportLeftOut(std::size_t leftOut);
    void showImportProblem(const juce::String& message);
    [[nodiscard]] ScalesPanel::Callbacks scalesPanelCallbacks();
    void showScaleRows();
    [[nodiscard]] bool rerankedByChords(const ViewState& state) const;
    [[nodiscard]] std::string rankedByLine() const;
    [[nodiscard]] DetectChoices detectChoicesNow() const;
    void detectScaleFrom(std::vector<sketch::SectionId> sections);
    void pickScale(const theory::Scale& scale);
    void setSongScale(std::string_view stepName, const theory::Scale& scale);
    void auditionScale(const theory::Scale& scale) const;

    GuitarComposerProcessor& processor_;
    FretboardView fretboard_;
    ScaleBar scaleBar_;
    SectionEditor editor_;
    ScalesPanel scalesPanel_;
    BottomPanel bottomPanel_{scalesPanel_};
    NextChordPopup nextChordPopup_;
    ConfirmPopup confirm_;
    ErrorPopup importProblem_;
    juce::TimedCallback importProblemTimeout_{[this]
                                              {
                                                  importProblemTimeout_.stopTimer();
                                                  importProblem_.dismiss();
                                              }};
    juce::TimedCallback playbackCheck_{[this] { showPlayback(); }};
    std::optional<ViewState> state_;
    std::uint64_t refreshedAtChange_ = 0;
    theory::ScaleFilters scaleFilters_;
    theory::SuggestionPool suggestionPool_ = theory::SuggestionPool::InScale;
    // Starting a drag can commit typing and change the scale, so a drop reads the chord from here.
    std::optional<sketch::SketchChord> draggedChord_;
    std::optional<sketch::SectionId> confirming_;
    std::optional<std::size_t> selected_;
    // View state, outside undo and not saved.
    std::vector<sketch::SectionId> selectedSections_;
    std::vector<sketch::SectionId> rankedBy_;
    std::optional<std::vector<sketch::SketchChord>> rankedChords_;
    std::optional<Selection> scrolledSelection_;
};

} // namespace guitarcomposer::plugin
