// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsController.h"

#include "engine/session/History.h"
#include "plugin/chords/ChordPlacement.h"
#include "plugin/chords/ChordText.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/midi/MidiImport.h"
#include "plugin/state/ProjectStore.h"

#include <format>
#include <utility>
#include <variant>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kAddSectionStep = "Add section";
constexpr std::string_view kImportMidiStep = "Import MIDI";
constexpr std::string_view kRenameSectionStep = "Rename section";
constexpr std::string_view kChangeRoleStep = "Change role";
constexpr std::string_view kDuplicateSectionStep = "Duplicate section";
constexpr std::string_view kClearSectionStep = "Clear section";
constexpr std::string_view kDeleteSectionStep = "Delete section";
constexpr std::string_view kAddRestStep = "Add rest";
constexpr std::string_view kTypeChordStep = "Type chord";
constexpr std::string_view kChangeChordNotesStep = "Change chord notes";
constexpr std::string_view kDeleteChordStep = "Delete chord";
constexpr std::string_view kDeleteChordsStep = "Delete chords";
constexpr std::string_view kCutChordsStep = "Cut chords";
constexpr std::string_view kDoubleChordLengthsStep = "Double chord lengths";
constexpr std::string_view kHalveChordLengthsStep = "Halve chord lengths";
constexpr std::string_view kPasteChordsStep = "Paste chords";
constexpr std::string_view kMoveChordStep = "Move chord";
constexpr std::string_view kMoveChordsStep = "Move chords";
constexpr std::string_view kCopyChordStep = "Copy chord";
constexpr std::string_view kCopyChordsStep = "Copy chords";
constexpr std::string_view kPickChordStep = "Pick chord";
constexpr std::string_view kAddChordStep = "Add chord";
constexpr std::string_view kAddChordsStep = "Add chords";
constexpr std::string_view kRemoveRepeatStep = "Remove repeat";
constexpr std::string_view kAddEndingsStep = "Add endings";
constexpr std::string_view kRemoveEndingsStep = "Remove endings";
constexpr std::string_view kMoveRepeatSignStep = "Move repeat sign";
constexpr auto kNothingMovedMessage = "The section is full, so nothing was moved.";

juce::String sectionPastMaxLengthMessage()
{
    return std::format("This section is longer than {} bars, so no more chords can be added.",
                       progression::kMaxBarsPerSection);
}

std::optional<progression::SlotRange> insertedSlotsOf(const progression::SlotChanges& changes)
{
    return changes.insertedSlots.count > 0 ? std::optional(changes.insertedSlots) : std::nullopt;
}

std::string_view slotDropStepName(const std::size_t slotCount, const bool copying)
{
    if (copying)
    {
        return slotCount == 1 ? kCopyChordStep : kCopyChordsStep;
    }
    return slotCount == 1 ? kMoveChordStep : kMoveChordsStep;
}

std::string_view chordDropStepName(const std::size_t chordCount, const RowDrop drop)
{
    if (chordCount > 1)
    {
        return kAddChordsStep;
    }
    return drop.kind == DropKind::Replace ? kPickChordStep : kAddChordStep;
}

std::optional<juce::String> problemAfter(const progression::SectionEdit& edit, const progression::EditResult& result)
{
    if (result.outcome == progression::EditOutcome::Rejected)
    {
        const bool movesSlots = std::holds_alternative<progression::MoveSlots>(edit);
        return movesSlots ? kNothingMovedMessage : kSectionFullMessage;
    }
    const auto leftOutCount = result.changes.leftOutCount;
    if (leftOutCount == 0)
    {
        return std::nullopt;
    }
    const bool addsOnlyChords = std::holds_alternative<progression::InsertChords>(edit);
    return addsOnlyChords ? leftOutChordsMessage(leftOutCount) : leftOutMessage(leftOutCount);
}

} // namespace

ChordsController::ChordsController(ProjectStore& store, Callbacks callbacks)
    : store_(store), callbacks_(std::move(callbacks))
{
}

void ChordsController::setSelectedSlotIndex(const std::optional<std::size_t> index)
{
    selection_.slotIndex = index;
}

std::optional<progression::SlotRange> ChordsController::updateSelection()
{
    const auto findSlotsToSelect = std::exchange(findSlotsToSelectOnUpdate_, nullptr);
    const auto slotsToSelect = findSlotsToSelect ? findSlotsToSelect() : std::nullopt;
    const auto currentId = currentSectionId();
    const bool otherSection = std::exchange(currentSectionAtLastUpdate_, currentId) != currentId;
    if (slotsToSelect)
    {
        // Set before the chord row selects the slots, or that would cancel the pending edit.
        selection_.slotIndex = slotsToSelect->count == 1 ? std::optional(slotsToSelect->first) : std::nullopt;
    }
    else if (otherSection)
    {
        selection_.slotIndex.reset();
    }
    selection_.sections = store_.read(
        [this](const ProjectState& project)
        { return stillSelected(selection_.sections, project.history.session(), project.currentSectionId); });
    return slotsToSelect;
}

void ChordsController::reportSectionPastMaxLength()
{
    const auto section = currentSection();
    if (!progression::isPastMaxLength(section, callbacks_.songMeter()))
    {
        sectionsReportedPastMaxLength_.erase(section.id);
        return;
    }
    if (sectionsReportedPastMaxLength_.insert(section.id).second)
    {
        callbacks_.onProblem(sectionPastMaxLengthMessage());
    }
}

void ChordsController::changeAndSelect(const std::function<void()>& change, FindSlotsToSelect findSlotsToSelect)
{
    findSlotsToSelectOnUpdate_ = std::move(findSlotsToSelect);
    change();
    if (findSlotsToSelectOnUpdate_)
    {
        callbacks_.onUpdateNeeded();
    }
}

void ChordsController::openSection(const session::SectionId id)
{
    // On a touch screen, another finger can press a tab during a resize.
    if (hasPendingEditToKeep())
    {
        return;
    }
    callbacks_.onEditStart();
    selection_.sections = {id};
    if (id == currentSectionId())
    {
        callbacks_.onUpdateNeeded();
        return;
    }
    store_.openSection(id);
}

void ChordsController::toggleSectionSelection(const session::SectionId id)
{
    selection_.sections = toggledSelection(selection_.sections, id, currentSectionId());
    callbacks_.onUpdateNeeded();
}

void ChordsController::addSection()
{
    addAndOpen(kAddSectionStep, [](session::Session& session) { return session::addSection(session); });
}

void ChordsController::addImportedSection(const session::Section& section)
{
    addAndOpen(kImportMidiStep,
               [&section](session::Session& session) { return session::addSection(session, section); });
}

void ChordsController::renameSection(const session::SectionId id, const std::string& name)
{
    editSection(kRenameSectionStep, id, [&name](session::Session& session, const std::size_t index)
                { session::renameSection(session.sections[index], name); });
}

void ChordsController::changeRole(const std::optional<session::SectionRole> role)
{
    editSection(kChangeRoleStep, currentSectionId(),
                [role](session::Session& session, const std::size_t index) { session.sections[index].role = role; });
}

void ChordsController::duplicateSection(const session::SectionId id)
{
    addAndOpen(kDuplicateSectionStep,
               [id](session::Session& session)
               {
                   const auto index = session::indexOf(session, id);
                   return index ? session::duplicateSection(session, *index) : std::nullopt;
               });
}

void ChordsController::clearSection(const session::SectionId id)
{
    editSection(kClearSectionStep, id, [](session::Session& session, const std::size_t index)
                { session::clearSection(session.sections[index]); });
}

void ChordsController::deleteSection(const session::SectionId id)
{
    editSection(kDeleteSectionStep, id,
                [](session::Session& session, const std::size_t index) { session::deleteSection(session, index); });
}

void ChordsController::addRest(const RowDrop drop)
{
    editCurrentSectionAndSelect(kAddRestStep,
                                progression::InsertBar{.index = drop.index, .segmentSource = drop.segmentSource},
                                insertedSlotsOf);
}

void ChordsController::commitTypedChord(const std::size_t index, std::optional<progression::Chord> chord)
{
    const auto section = currentSection();
    const bool addsRest = !chord && index >= section.slots.size();
    editCurrentSection(addsRest ? kAddRestStep : kTypeChordStep, editFromTyping(section, index, std::move(chord)));
}

void ChordsController::changeChordNotes(const std::size_t index, std::optional<progression::Chord> chord)
{
    editCurrentSection(kChangeChordNotesStep, progression::ReplaceChord{.index = index, .chord = std::move(chord)});
}

void ChordsController::deleteSlots(const std::vector<std::size_t>& indices)
{
    editCurrentSectionAndSelect(indices.size() == 1 ? kDeleteChordStep : kDeleteChordsStep,
                                progression::DeleteSlots{.indices = indices},
                                [this, first = indices.front()](const progression::SlotChanges&)
                                {
                                    const bool hasFollowingSlot = first < currentSection().slots.size();
                                    return progression::SlotRange{.first = first, .count = hasFollowingSlot ? 1u : 0u};
                                });
}

void ChordsController::cutSlots(const std::vector<std::size_t>& indices)
{
    editCurrentSection(kCutChordsStep, progression::CutSlots{.indices = indices});
}

void ChordsController::multiplySlotLengths(const progression::MultiplySlotLengths& edit)
{
    editCurrentSection(edit.factor < 1.0 ? kHalveChordLengthsStep : kDoubleChordLengthsStep, edit);
}

std::optional<progression::SlotRange> ChordsController::pasteSlots(std::vector<progression::ChordSlot> slots,
                                                                   const std::optional<std::size_t> lastSelected)
{
    const auto target = progression::pastePoint(currentSection(), lastSelected);
    return addSlotsAndSelect(kPasteChordsStep, progression::InsertSlots{.slots = std::move(slots), .target = target});
}

void ChordsController::importSlots(const progression::InsertSlots& edit)
{
    addSlotsAndSelect(kImportMidiStep, edit);
}

void ChordsController::dropSlots(const std::vector<std::size_t>& dragged, const RowDrop drop, const bool copying)
{
    editCurrentSectionAndSelect(slotDropStepName(dragged.size(), copying), slotDropEdit(dragged, drop, copying),
                                [this, copying](const progression::SlotChanges& changes)
                                { return copying ? slotsToSelectAfterAdding(changes) : insertedSlotsOf(changes); });
}

std::optional<progression::SlotRange> ChordsController::dropChords(std::vector<progression::Chord> chords,
                                                                   const RowDrop drop)
{
    const auto stepName = chordDropStepName(chords.size(), drop);
    return addSlotsAndSelect(stepName, chordDropEdit(std::move(chords), drop));
}

void ChordsController::removeRepeat()
{
    editCurrentSection(kRemoveRepeatStep, progression::RemoveRepeat{});
}

void ChordsController::addOrRemoveEndings(const std::size_t firstSelected)
{
    if (session::hasEndings(currentSection()))
    {
        editCurrentSection(kRemoveEndingsStep, progression::RemoveEndings{});
        return;
    }
    editCurrentSection(kAddEndingsStep, progression::AddEndings{firstSelected});
}

void ChordsController::moveRepeatSign(const SignPosition target)
{
    editCurrentSection(kMoveRepeatSignStep, signMoveEdit(target));
}

void ChordsController::undo()
{
    undoOrRedo([this] { store_.undo(); });
}

void ChordsController::redo()
{
    undoOrRedo([this] { store_.redo(); });
}

void ChordsController::undoOrRedo(const std::function<void()>& step)
{
    callbacks_.onEditStart();
    const auto before = store_.read(committedCurrentSectionIn);
    changeAndSelect(step, [&] { return selectedSlotAfterChange(before); });
}

std::optional<progression::SlotRange> ChordsController::selectedSlotAfterChange(const session::Section& before) const
{
    const auto after = store_.read(committedCurrentSectionIn);
    if (!selection_.slotIndex || after.id != before.id)
    {
        return std::nullopt;
    }
    return session::slotAfterChange(before, after, *selection_.slotIndex)
        .transform([](const std::size_t slot) { return progression::SlotRange{.first = slot, .count = 1}; });
}

session::SectionId ChordsController::currentSectionId() const
{
    return store_.read([](const ProjectState& project) { return project.currentSectionId; });
}

session::Section ChordsController::currentSection() const
{
    return store_.read([](const ProjectState& project) { return currentSectionIn(project); });
}

bool ChordsController::hasPendingEditToKeep() const
{
    return store_.read([](const ProjectState& project)
                       { return project.history.hasPendingEdit(session::PendingEditKind::KeptAtEnd); });
}

void ChordsController::editSection(const std::string_view stepName, const session::SectionId id,
                                   const std::function<void(session::Session&, std::size_t index)>& change)
{
    callbacks_.onEditStart();
    store_.editSession(stepName,
                       [id, &change](session::Session& session)
                       {
                           if (const auto index = session::indexOf(session, id))
                           {
                               change(session, *index);
                           }
                       });
}

std::optional<progression::SlotRange>
ChordsController::slotsToSelectAfterAdding(const progression::SlotChanges& changes) const
{
    const auto added = insertedSlotsOf(changes);
    if (!added || !callbacks_.isEditingChord())
    {
        return added;
    }
    const auto editedSlot = changes.indexAfterEdit(*selection_.slotIndex);
    return progression::SlotRange{.first = editedSlot.value_or(added->first), .count = 1};
}

std::optional<progression::SlotRange> ChordsController::addSlotsAndSelect(const std::string_view stepName,
                                                                          const progression::SectionEdit& edit)
{
    const auto changes = editCurrentSectionAndSelect(stepName, edit, [this](const progression::SlotChanges& added)
                                                     { return slotsToSelectAfterAdding(added); });
    return insertedSlotsOf(changes);
}

void ChordsController::editCurrentSection(const std::string_view stepName, const progression::SectionEdit& edit)
{
    editCurrentSectionAndSelect(stepName, edit, [](const progression::SlotChanges&) { return std::nullopt; });
}

progression::SlotChanges
ChordsController::editCurrentSectionAndSelect(const std::string_view stepName, const progression::SectionEdit& edit,
                                              const FindSlotsToSelectAfterEdit& findSlotsToSelectAfterEdit)
{
    const auto songMeter = callbacks_.songMeter();
    const auto id = currentSectionId();
    progression::EditResult result;
    const auto applyToSection = [&](session::Session& session)
    {
        auto& section = session.sections[*session::indexOf(session, id)];
        result = progression::applyEdit(section, edit, songMeter);
        section = std::move(result.section);
    };
    changeAndSelect([&] { store_.editSession(stepName, applyToSection); },
                    [&] { return findSlotsToSelectAfterEdit(result.changes); });
    if (const auto problem = problemAfter(edit, result))
    {
        callbacks_.onProblem(*problem);
    }
    return result.changes;
}

void ChordsController::addAndOpen(const std::string_view stepName,
                                  const std::function<std::optional<std::size_t>(session::Session&)>& add)
{
    callbacks_.onEditStart();
    store_.addAndOpenSection(stepName, add);
}

} // namespace guitarcomposer::plugin
