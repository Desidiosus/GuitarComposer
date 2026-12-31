// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"
#include "engine/session/Session.h"
#include "plugin/PendingSectionEdit.h"
#include "plugin/PluginProcessor.h"
#include "plugin/chords/ChordRowLayout.h"
#include "plugin/chords/ChordText.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/ui/MidiImporter.h"
#include "plugin/ui/chords/ChordEditor.h"
#include "plugin/ui/chords/ChordIdeas.h"
#include "plugin/ui/chords/ChordsViewState.h"
#include "plugin/ui/chords/RecordingEditor.h"
#include "plugin/ui/chords/ScaleChoices.h"
#include "plugin/ui/chords/SectionEditor.h"
#include "plugin/ui/chords/WorkAreaPanel.h"
#include "plugin/ui/components/ConfirmPopup.h"
#include "plugin/ui/components/ErrorPopup.h"
#include "plugin/ui/components/SiblingShadow.h"
#include "plugin/ui/fretboard/FretboardView.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace guitarcomposer::plugin
{

class ChordsView final : public juce::Component, public juce::DragAndDropContainer, juce::ChangeListener
{
  public:
    explicit ChordsView(GuitarComposerProcessor& processor);
    ~ChordsView() override;

    void undo();
    void redo();

    void resized() override;
    void visibilityChanged() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

  private:
    struct ScrollTarget
    {
        session::SectionId section{};
        std::optional<std::size_t> slot;
        std::optional<progression::Chord> hoveredChord;

        bool operator==(const ScrollTarget&) const = default;
    };

    using FindSlotsToSelect = std::function<std::optional<progression::SlotRange>()>;
    using FindSlotsToSelectAfterEdit =
        std::function<std::optional<progression::SlotRange>(const progression::SlotChanges&)>;
    using CheckedEntry = std::variant<TypingProblem, TypedUnchanged, TypedRest, progression::Chord>;

    void dismissConfirmWithoutSection(const session::Session& session);
    void dismissImportOnSessionChange(const ChordsViewState& state);
    [[nodiscard]] ChordsViewState readViewState() const;
    void refresh();
    void keepSectionChoices(ChordsViewState& state);
    [[nodiscard]] ChordRow::Callbacks chordRowCallbacks();
    [[nodiscard]] SectionTabs::Callbacks tabCallbacks();
    [[nodiscard]] RoleAndMoodCallbacks roleAndMoodCallbacks();
    [[nodiscard]] SectionDragButton::Callbacks sectionDragCallbacks() const;
    [[nodiscard]] PlaybackButtons::Callbacks playbackCallbacks() const;
    [[nodiscard]] ChordIdeas::Callbacks chordIdeasCallbacks();
    [[nodiscard]] ScaleChoices::Callbacks scaleChoicesCallbacks();
    [[nodiscard]] MidiImporter::Callbacks importerCallbacks();
    [[nodiscard]] RecordingEditor::Callbacks recordingEditorCallbacks();
    void openPanel(WorkAreaPanel panel);
    void setWorkAreaVisible(bool visible);
    [[nodiscard]] ChordEditor::Callbacks chordEditorCallbacks();
    void openChordEditor(std::size_t slot);
    void updateChordEditor();
    void showPlayback();
    [[nodiscard]] session::Section sectionBeforePendingEdit() const;
    void resizeSlots(const progression::SectionEdit& edit);
    void cancelResize();
    void pressRepeat(const std::vector<std::size_t>& selected);
    void pressEndings(std::size_t firstSelected);
    [[nodiscard]] const session::Section& currentSectionIn(const session::Session& session) const;
    void openSection(session::SectionId id);
    template <typename Change>
    auto editSectionWithId(std::string_view stepName, session::SectionId id, Change&& change) const;
    template <typename Change> auto editSection(std::string_view stepName, Change&& change) const;
    /// Returns whether the section changed.
    bool applySectionEdit(std::string_view stepName, const progression::SectionEdit& edit) const;
    progression::SlotChanges applySectionEditAndSelect(std::string_view stepName, const progression::SectionEdit& edit,
                                                       const FindSlotsToSelectAfterEdit& findSlotsToSelectAfterEdit);
    void changeAndSelect(const std::function<void()>& change, FindSlotsToSelect findSlotsToSelect);
    void startPendingEdit(std::string_view stepName);
    void changeSectionInPendingEdit(const std::function<void(session::Section&)>& change);
    void applySectionEditInPendingEdit(const progression::SectionEdit& edit);
    void addAndOpen(std::string_view stepName, const std::function<std::optional<std::size_t>(session::Session&)>& add);
    void addSection();
    void renameSection(session::SectionId id, const std::string& name);
    void duplicateSection(session::SectionId id);
    [[nodiscard]] const session::Section* sectionWithId(session::SectionId id) const;
    void confirmFor(session::SectionId id, Confirmation confirmation, std::function<void()> act);
    void askToClear(session::SectionId id);
    void askToDelete(session::SectionId id);
    void deleteSection(session::SectionId id);
    void undoOrRedo(const std::function<void()>& step);
    [[nodiscard]] std::optional<progression::SlotRange> slotsToSelectAfterChange(const session::Section& before) const;
    [[nodiscard]] CheckedEntry checkEntry(const session::Session& session, std::size_t index, const std::string& typed,
                                          const std::string& opened) const;
    [[nodiscard]] static std::optional<std::string> problemIn(const CheckedEntry& entry);
    [[nodiscard]] std::optional<std::string> problemWith(std::size_t index, const std::string& typed,
                                                         const std::string& opened) const;
    [[nodiscard]] std::optional<std::string> commitTypedChord(std::size_t index, const std::string& typed,
                                                              const std::string& opened);
    void audition(std::size_t slot) const;
    void select(std::optional<std::size_t> slot);
    void editNotesAt(const FretClick& click);
    [[nodiscard]] const progression::ChordSlot* selectedSlot(const ChordsViewState& state) const;
    [[nodiscard]] std::optional<progression::Chord> hoveredChord() const;
    [[nodiscard]] std::optional<FretboardChord> selectedChord(const ChordsViewState& state) const;
    [[nodiscard]] std::optional<FretboardChord> fretboardChord(const ChordsViewState& state) const;
    [[nodiscard]] FretboardModel fretboardModel(const ChordsViewState& state) const;
    void updateFretboard();
    [[nodiscard]] std::optional<theory::Scale> songScaleOf(const session::Session& session) const;
    void dropDraggedSlots(std::string_view stepName, std::span<const std::size_t> dragged, RowDrop drop, bool copying);
    [[nodiscard]] std::optional<progression::SlotRange>
    slotsToSelectAfterAdding(const progression::SlotChanges& changes) const;
    std::optional<progression::SlotRange>
    addSlotsAndSelect(std::string_view stepName, const progression::SectionEdit& edit,
                      juce::String (*leftOutMessageFor)(std::size_t leftOutCount));
    std::optional<progression::SlotRange> dropDraggedChords(RowDrop drop, std::span<const DraggedChord> chords);
    void reportLeftOut(const progression::SlotChanges& changes,
                       juce::String (*leftOutMessageFor)(std::size_t leftOutCount));
    void reportSectionPastMaxLength();
    void showProblem(const juce::String& message);

    GuitarComposerProcessor& processor_;
    // Outlives the components below, because closing their popups ends it.
    std::optional<PendingSectionEdit> pendingEdit_;
    FretboardView fretboard_;
    ChordIdeas chordIdeas_;
    SectionEditor editor_;
    ScaleChoices scaleChoices_;
    RecordingEditor recordingEditor_;
    ChordEditor chordEditor_;
    SiblingShadow scaleBarShadow_{chordIdeas_.scaleBar(), kSurfaceShadowStyle};
    SiblingShadow sectionEditorShadow_{editor_, kSurfaceShadowStyle, [this] { return editor_.panelArea(); }};
    SiblingShadow scaleListShadow_{scaleChoices_.panel(), kSurfaceShadowStyle,
                                   [this] { return scaleChoices_.panel().headerArea(); }};
    SiblingShadow recordHeaderShadow_{recordingEditor_.panel(), kSurfaceShadowStyle,
                                      [this] { return recordingEditor_.panel().headerArea(); }};
    MidiImporter importer_;
    ConfirmPopup confirm_;
    ErrorPopup problemPopup_;
    juce::TimedCallback problemTimeout_{[this]
                                        {
                                            problemTimeout_.stopTimer();
                                            problemPopup_.dismiss();
                                        }};
    juce::TimedCallback playbackCheck_{[this] { showPlayback(); }};
    std::optional<ChordsViewState> state_;
    std::optional<session::SectionId> confirming_;
    std::optional<std::size_t> selectedSlot_;
    // Set before a change, because the refresh for it runs before the change returns.
    FindSlotsToSelect findSlotsToSelectOnRefresh_;
    // View state, outside undo and not saved.
    std::vector<session::SectionId> selectedSections_;
    std::optional<ScrollTarget> lastScrollTarget_;
    std::optional<session::SectionId> sectionReportedPastMaxLength_;
    WorkAreaPanel workAreaPanel_ = WorkAreaPanel::Scales;
};

} // namespace guitarcomposer::plugin
