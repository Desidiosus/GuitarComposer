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

bool History::changeSession(const std::function<void(Session&)>& change)
{
    auto changed = std::make_shared<Session>(*session_);
    change(*changed);
    if (*changed == *session_)
    {
        return false;
    }
    session_ = std::move(changed);
    return true;
}

bool History::edit(const std::string_view stepName, const std::function<void(Session&)>& change)
{
    if (transactionCancelled_)
    {
        return false;
    }
    const bool cancelled = cancelPendingEdit();
    auto before = session_;
    if (!changeSession(change))
    {
        return cancelled;
    }
    if (!transaction_)
    {
        push({.name = std::string(stepName), .session = std::move(before)});
    }
    return true;
}

void History::beginTransaction(const std::string_view stepName)
{
    cancelPendingEdit();
    if (!inTransaction())
    {
        transaction_ = Step{.name = std::string(stepName), .session = session_};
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
    if (!changeSession(change))
    {
        return false;
    }
    if (!beforePendingEdit_)
    {
        beforePendingEdit_ = Step{.name = std::string(stepName), .session = std::move(before)};
    }
    else if (*session_ == *beforePendingEdit_->session)
    {
        cancelPendingEdit();
    }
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
    return beforePendingEdit_ ? *beforePendingEdit_->session : *session_;
}

std::shared_ptr<const Session> History::committedSession() const
{
    if (beforePendingEdit_)
    {
        return beforePendingEdit_->session;
    }
    return transaction_ ? transaction_->session : session_;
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
    if (*before.session == *session_)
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
    if (cancelPendingEdit())
    {
        return StepChange{};
    }
    if (inTransaction() || from.empty())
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
