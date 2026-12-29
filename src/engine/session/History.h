// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Session.h"

#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::session
{

inline constexpr std::size_t kMaxUndoSteps = 100;

struct StepNames
{
    std::optional<std::string> undo;
    std::optional<std::string> redo;

    bool operator==(const StepNames&) const = default;
};

struct StepChange
{
    /// Empty when the step changed no section, such as a key change
    std::optional<ChangedSection> section;
};

enum class PendingEditKind
{
    KeptAtEnd,
    CancelledAtEnd
};

class History
{
  public:
    explicit History(Session session = newSession());

    [[nodiscard]] const Session& session() const;
    /// Each edit makes a new session, so an unchanged pointer means an unchanged session.
    [[nodiscard]] std::shared_ptr<const Session> shared() const;
    /// Runs \p change twice while a PendingEditKind::CancelledAtEnd edit is pending, so both runs must do the same.
    bool edit(std::string_view stepName, const std::function<void(Session&)>& change);
    /// One edit of each kind can be pending at a time. A new one ends the old one.
    void startPendingEdit(std::string_view stepName, PendingEditKind kind);
    /// Can run \p change twice, so both runs must do the same.
    /// A PendingEditKind::CancelledAtEnd edit should only change chords in existing slots.
    /// Undo and redo lose its other changes.
    bool changePendingEdit(PendingEditKind kind, const std::function<void(Session&)>& change);
    bool endPendingEdit(PendingEditKind kind);
    bool keepEditInsteadOfCancelling();
    [[nodiscard]] bool hasPendingEdit(PendingEditKind kind) const;
    /// Leaves out only a PendingEditKind::CancelledAtEnd edit.
    [[nodiscard]] const Session& sessionToSave() const;
    /// Leaves out every pending edit.
    [[nodiscard]] std::shared_ptr<const Session> committedSession() const;
    std::optional<StepChange> undo();
    std::optional<StepChange> redo();
    [[nodiscard]] StepNames stepNames() const;
    void reset(Session session);

  private:
    struct Step
    {
        std::string name;
        std::shared_ptr<const Session> session;
    };

    static bool changeSession(std::shared_ptr<const Session>& session, const std::function<void(Session&)>& change);
    void endEditToCancelIfUnchanged();
    bool pushIfChanged(Step before);
    void push(Step step);
    std::optional<StepChange> moveStep(std::deque<Step>& from, std::deque<Step>& to);

    std::shared_ptr<const Session> session_;
    std::deque<Step> undo_;
    std::deque<Step> redo_;
    std::optional<Step> stepBeforeEditToKeep_;
    std::optional<Step> stepWithEditToCancel_;
};

} // namespace guitarcomposer::session
