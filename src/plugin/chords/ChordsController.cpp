// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsController.h"

#include "engine/session/History.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/state/ProjectStore.h"

#include <utility>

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
    const auto currentSection = currentSectionId();
    const bool otherSection = std::exchange(currentSectionAtLastUpdate_, currentSection) != currentSection;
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

void ChordsController::addAndOpen(const std::string_view stepName,
                                  const std::function<std::optional<std::size_t>(session::Session&)>& add)
{
    callbacks_.onEditStart();
    store_.addAndOpenSection(stepName, add);
}

} // namespace guitarcomposer::plugin
