// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/progression/ChordSlot.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/session/Session.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordRowLayout.h"
#include "plugin/chords/ChordsViewState.h"

#include <cstddef>
#include <functional>
#include <juce_core/juce_core.h>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

class ProjectStore;

class ChordsController
{
  public:
    struct Callbacks
    {
        /// Commit a chord name that is being typed.
        std::function<void()> onEditStart;
        /// Called when the selection may have changed without a change to the project.
        std::function<void()> onUpdateNeeded;
        std::function<theory::Meter()> songMeter;
        std::function<bool()> isEditingChord;
        std::function<void(const juce::String& message)> onProblem;
    };

    ChordsController(ProjectStore& store, Callbacks callbacks);

    [[nodiscard]] const ChordsViewSelection& selection() const { return selection_; }
    void setSelectedSlotIndex(std::optional<std::size_t> index);
    /// Call it after every change to the project and from Callbacks::onUpdateNeeded. Returns the slots to select in the
    /// chord row.
    std::optional<progression::SlotRange> updateSelection();
    /// Reports the current section once. Reports it again if it gets within the max length and then passes it.
    void reportSectionPastMaxLength();

    void openSection(session::SectionId id);
    void toggleSectionSelection(session::SectionId id);
    void addSection();
    void addImportedSection(const session::Section& section);
    void renameSection(session::SectionId id, const std::string& name);
    void changeRole(std::optional<session::SectionRole> role);
    void duplicateSection(session::SectionId id);
    void clearSection(session::SectionId id);
    void deleteSection(session::SectionId id);

    void addRest(RowDrop drop);
    /// Adds a slot if \p index is the slot count.
    void commitTypedChord(std::size_t index, std::optional<progression::Chord> chord);
    void changeChordNotes(std::size_t index, std::optional<progression::Chord> chord);
    void deleteSlots(const std::vector<std::size_t>& indices);
    void cutSlots(const std::vector<std::size_t>& indices);
    void multiplySlotLengths(const progression::MultiplySlotLengths& edit);
    std::optional<progression::SlotRange> pasteSlots(std::vector<progression::ChordSlot> slots,
                                                     std::optional<std::size_t> lastSelected);
    void importSlots(const progression::InsertSlots& edit);
    void dropSlots(const std::vector<std::size_t>& dragged, RowDrop drop, bool copying);
    std::optional<progression::SlotRange> dropChords(std::vector<progression::Chord> chords, RowDrop drop);
    void removeRepeat();
    void addOrRemoveEndings(std::size_t firstSelected);
    void moveRepeatSign(SignPosition target);

    void undo();
    void redo();

  private:
    using FindSlotsToSelect = std::function<std::optional<progression::SlotRange>()>;
    using FindSlotsToSelectAfterEdit =
        std::function<std::optional<progression::SlotRange>(const progression::SlotChanges&)>;

    [[nodiscard]] session::SectionId currentSectionId() const;
    [[nodiscard]] session::Section currentSection() const;
    [[nodiscard]] bool hasPendingEditToKeep() const;
    void editSection(std::string_view stepName, session::SectionId id,
                     const std::function<void(session::Session&, std::size_t index)>& change);
    void changeAndSelect(const std::function<void()>& change, FindSlotsToSelect findSlotsToSelect);
    [[nodiscard]] std::optional<progression::SlotRange>
    slotsToSelectAfterAdding(const progression::SlotChanges& changes) const;
    std::optional<progression::SlotRange> addSlotsAndSelect(std::string_view stepName,
                                                            const progression::SectionEdit& edit);
    void editCurrentSection(std::string_view stepName, const progression::SectionEdit& edit);
    progression::SlotChanges editCurrentSectionAndSelect(std::string_view stepName,
                                                         const progression::SectionEdit& edit,
                                                         const FindSlotsToSelectAfterEdit& findSlotsToSelectAfterEdit);
    void undoOrRedo(const std::function<void()>& step);
    [[nodiscard]] std::optional<progression::SlotRange> selectedSlotAfterChange(const session::Section& before) const;
    void addAndOpen(std::string_view stepName, const std::function<std::optional<std::size_t>(session::Session&)>& add);

    ProjectStore& store_;
    Callbacks callbacks_;
    // Outside undo and not saved.
    ChordsViewSelection selection_;
    session::SectionId currentSectionAtLastUpdate_{};
    // Set before a change, because the selection is updated before the change returns.
    FindSlotsToSelect findSlotsToSelectOnUpdate_;
    std::set<session::SectionId> sectionsReportedPastMaxLength_;
};

} // namespace guitarcomposer::plugin
