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

class History
{
  public:
    explicit History(Session session = newSession());

    [[nodiscard]] const Session& session() const;
    /// Each edit makes a new session, so an unchanged pointer means an unchanged session.
    [[nodiscard]] std::shared_ptr<const Session> shared() const;
    /// Runs \p change twice during a pending edit, so both runs must do the same.
    bool edit(std::string_view stepName, const std::function<void(Session&)>& change);
    void beginTransaction(std::string_view stepName);
    bool endTransaction();
    [[nodiscard]] bool inTransaction() const;
    /// An edit made while it is pending becomes an undo step without it. Undo and redo only cancel it.
    bool applyPendingEdit(std::string_view stepName, const std::function<void(Session&)>& change);
    bool keepPendingEdit();
    bool cancelPendingEdit();
    [[nodiscard]] bool hasPendingEdit() const { return beforePendingEdit_.has_value(); }
    [[nodiscard]] const Session& sessionWithoutPendingEdit() const;
    /// Leaves out a transaction or pending edit until it ends.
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
    bool changeSessionWithStep(std::shared_ptr<const Session>& session, std::string_view stepName,
                               const std::function<void(Session&)>& change);
    void endPendingEditIfUnchanged();
    [[nodiscard]] const std::shared_ptr<const Session>& sharedWithoutPendingEdit() const;
    bool pushIfChanged(Step before);
    void push(Step step);
    std::optional<StepChange> moveStep(std::deque<Step>& from, std::deque<Step>& to);

    std::shared_ptr<const Session> session_;
    std::deque<Step> undo_;
    std::deque<Step> redo_;
    std::optional<Step> transaction_;
    std::optional<Step> beforePendingEdit_;
    bool transactionCancelled_ = false;
};

} // namespace guitarcomposer::session
