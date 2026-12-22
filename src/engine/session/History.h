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
    bool edit(std::string_view stepName, const std::function<void(Session&)>& change);
    void beginTransaction(std::string_view stepName);
    bool endTransaction();
    [[nodiscard]] bool inTransaction() const;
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

    void push(Step step);
    std::optional<StepChange> moveStep(std::deque<Step>& from, std::deque<Step>& to);

    std::shared_ptr<const Session> session_;
    std::deque<Step> undo_;
    std::deque<Step> redo_;
    std::optional<Step> transaction_;
    bool transactionCancelled_ = false;
};

} // namespace guitarcomposer::session
