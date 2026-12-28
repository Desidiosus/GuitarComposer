// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/History.h"
#include "engine/session/Session.h"

#include <functional>
#include <memory>
#include <optional>
#include <string_view>

namespace guitarcomposer::plugin
{

/// The current section always names a section in the session.
class Project
{
  public:
    explicit Project(session::Session session = session::newSession());

    [[nodiscard]] const session::Session& session() const { return history_.session(); }
    [[nodiscard]] std::shared_ptr<const session::Session> shared() const { return history_.shared(); }
    [[nodiscard]] session::SectionId currentSectionId() const { return current_; }
    [[nodiscard]] const session::Section& currentSection() const;
    /// Returns whether the current section changed. Leaving a section ends a pending
    /// session::PendingEditKind::CancelledAtEnd edit.
    bool open(session::SectionId id);

    bool edit(std::string_view stepName, const std::function<void(session::Session&)>& change);
    void startPendingEdit(const std::string_view stepName, const session::PendingEditKind kind)
    {
        history_.startPendingEdit(stepName, kind);
    }
    bool changePendingEdit(session::PendingEditKind kind, const std::function<void(session::Section&)>& change);
    bool endPendingEdit(const session::PendingEditKind kind) { return history_.endPendingEdit(kind); }
    bool keepEditInsteadOfCancelling() { return history_.keepEditInsteadOfCancelling(); }
    [[nodiscard]] bool hasPendingEdit(const session::PendingEditKind kind) const
    {
        return history_.hasPendingEdit(kind);
    }
    [[nodiscard]] const session::Session& sessionToSave() const { return history_.sessionToSave(); }
    [[nodiscard]] std::shared_ptr<const session::Session> committedSession() const
    {
        return history_.committedSession();
    }
    bool undo();
    bool redo();
    [[nodiscard]] session::StepNames stepNames() const { return history_.stepNames(); }
    void reset(session::Session session, session::SectionId current);

  private:
    bool openAfterUndoOrRedo(const std::optional<session::StepChange>& change);

    session::History history_;
    session::SectionId current_{};
};

} // namespace guitarcomposer::plugin
