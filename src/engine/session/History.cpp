// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/History.h"

#include <memory>
#include <utility>

namespace guitarcomposer::session
{

History::History(Session session) : session_(std::make_shared<const Session>(std::move(session))) {}

const Session& History::session() const
{
    return *session_;
}

std::shared_ptr<const Session> History::shared() const
{
    return session_;
}

bool History::changeSession(std::shared_ptr<const Session>& session, const std::function<void(Session&)>& change)
{
    auto changed = std::make_shared<Session>(*session);
    change(*changed);
    if (*changed == *session)
    {
        return false;
    }
    session = std::move(changed);
    return true;
}

bool History::changeSessionWithStep(std::shared_ptr<const Session>& session, const std::string_view stepName,
                                    const std::function<void(Session&)>& change)
{
    auto before = session;
    if (!changeSession(session, change))
    {
        return false;
    }
    if (!transaction_)
    {
        push({.name = std::string(stepName), .session = std::move(before)});
    }
    return true;
}

bool History::edit(const std::string_view stepName, const std::function<void(Session&)>& change)
{
    if (transactionCancelled_)
    {
        return false;
    }
    if (!beforePendingEdit_)
    {
        return changeSessionWithStep(session_, stepName, change);
    }
    const bool changed = changeSessionWithStep(beforePendingEdit_->session, stepName, change);
    const bool pendingSessionChanged = changeSession(session_, change);
    endPendingEditIfUnchanged();
    return changed || pendingSessionChanged;
}

void History::endPendingEditIfUnchanged()
{
    if (*session_ == *beforePendingEdit_->session)
    {
        cancelPendingEdit();
    }
}

const std::shared_ptr<const Session>& History::sharedWithoutPendingEdit() const
{
    return beforePendingEdit_ ? beforePendingEdit_->session : session_;
}

void History::beginTransaction(const std::string_view stepName)
{
    if (!inTransaction())
    {
        transaction_ = Step{.name = std::string(stepName), .session = sharedWithoutPendingEdit()};
    }
}

bool History::endTransaction()
{
    if (std::exchange(transactionCancelled_, false) || !transaction_)
    {
        return false;
    }
    return pushIfChanged(*std::exchange(transaction_, std::nullopt));
}

bool History::inTransaction() const
{
    return transaction_.has_value() || transactionCancelled_;
}

bool History::applyPendingEdit(const std::string_view stepName, const std::function<void(Session&)>& change)
{
    if (inTransaction())
    {
        return false;
    }
    auto before = session_;
    if (!changeSession(session_, change))
    {
        return false;
    }
    if (!beforePendingEdit_)
    {
        beforePendingEdit_ = Step{.name = std::string(stepName), .session = std::move(before)};
    }
    endPendingEditIfUnchanged();
    return true;
}

bool History::keepPendingEdit()
{
    if (!beforePendingEdit_)
    {
        return false;
    }
    push(*std::exchange(beforePendingEdit_, std::nullopt));
    return true;
}

bool History::cancelPendingEdit()
{
    if (!beforePendingEdit_)
    {
        return false;
    }
    session_ = std::exchange(beforePendingEdit_, std::nullopt)->session;
    return true;
}

const Session& History::sessionWithoutPendingEdit() const
{
    return *sharedWithoutPendingEdit();
}

std::shared_ptr<const Session> History::committedSession() const
{
    return transaction_ ? transaction_->session : sharedWithoutPendingEdit();
}

std::optional<StepChange> History::undo()
{
    return moveStep(undo_, redo_);
}

std::optional<StepChange> History::redo()
{
    return moveStep(redo_, undo_);
}

StepNames History::stepNames() const
{
    if (beforePendingEdit_)
    {
        return {.undo = beforePendingEdit_->name, .redo = std::nullopt};
    }
    const auto lastName = [](const std::deque<Step>& steps)
    { return steps.empty() ? std::nullopt : std::optional(steps.back().name); };
    return {.undo = lastName(undo_), .redo = lastName(redo_)};
}

void History::reset(Session session)
{
    session_ = std::make_shared<const Session>(std::move(session));
    undo_.clear();
    redo_.clear();
    beforePendingEdit_.reset();
    if (transaction_)
    {
        transaction_.reset();
        transactionCancelled_ = true;
    }
}

bool History::pushIfChanged(Step before)
{
    if (*before.session == sessionWithoutPendingEdit())
    {
        return false;
    }
    push(std::move(before));
    return true;
}

void History::push(Step step)
{
    redo_.clear();
    undo_.push_back(std::move(step));
    if (undo_.size() > kMaxUndoSteps)
    {
        undo_.pop_front();
    }
}

std::optional<StepChange> History::moveStep(std::deque<Step>& from, std::deque<Step>& to)
{
    if (inTransaction())
    {
        return std::nullopt;
    }
    if (cancelPendingEdit())
    {
        return StepChange{};
    }
    if (from.empty())
    {
        return std::nullopt;
    }
    auto step = std::move(from.back());
    from.pop_back();
    std::swap(session_, step.session);
    StepChange change{.section = changedSection(*step.session, *session_)};
    to.push_back(std::move(step));
    return change;
}

} // namespace guitarcomposer::session
