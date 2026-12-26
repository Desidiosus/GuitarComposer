// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/session/History.h"
#include "engine/session/Session.h"

#include <functional>
#include <memory>
#include <optional>
#include <span>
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
    /// Returns whether the current section changed.
    bool open(session::SectionId id);

    bool edit(std::string_view stepName, const std::function<void(session::Session&)>& change);
    bool addTake(std::span<const analysis::NoteEvent> take, const theory::Meter& songMeter);
    void beginTransaction(const std::string_view stepName) { history_.beginTransaction(stepName); }
    bool endTransaction() { return history_.endTransaction(); }
    [[nodiscard]] bool inTransaction() const { return history_.inTransaction(); }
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
