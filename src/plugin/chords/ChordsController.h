// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "engine/session/Session.h"
#include "plugin/chords/ChordsViewState.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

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
    };

    ChordsController(ProjectStore& store, Callbacks callbacks);

    [[nodiscard]] const ChordsViewSelection& selection() const { return selection_; }
    void setSelectedSlotIndex(std::optional<std::size_t> index);
    /// Call it after every change to the project.
    void updateSelection();

    void openSection(session::SectionId id);
    void toggleSectionSelection(session::SectionId id);
    void addSection();
    void addImportedSection(const session::Section& section);
    void renameSection(session::SectionId id, const std::string& name);
    void changeRole(std::optional<session::SectionRole> role);
    void duplicateSection(session::SectionId id);
    void clearSection(session::SectionId id);
    void deleteSection(session::SectionId id);

  private:
    [[nodiscard]] session::SectionId currentSectionId() const;
    [[nodiscard]] bool hasPendingEditToKeep() const;
    void editSection(std::string_view stepName, session::SectionId id,
                     const std::function<void(session::Session&, std::size_t index)>& change);
    void addAndOpen(std::string_view stepName, const std::function<std::optional<std::size_t>(session::Session&)>& add);

    ProjectStore& store_;
    Callbacks callbacks_;
    // Outside undo and not saved.
    ChordsViewSelection selection_;
};

} // namespace guitarcomposer::plugin
