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

bool History::edit(const std::string_view stepName, const std::function<void(Session&)>& change)
{
    if (transactionCancelled_)
    {
        return false;
    }
    auto changed = std::make_shared<Session>(*session_);
    change(*changed);
    if (*changed == *session_)
    {
        return false;
    }
    auto before = std::exchange(session_, std::move(changed));
    if (!transaction_)
    {
        push({.name = std::string(stepName), .session = std::move(before)});
    }
    return true;
}

void History::beginTransaction(const std::string_view stepName)
{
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
    auto started = *std::exchange(transaction_, std::nullopt);
    if (*started.session == *session_)
    {
        return false;
    }
    push(std::move(started));
    return true;
}

bool History::inTransaction() const
{
    return transaction_.has_value() || transactionCancelled_;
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
    const auto lastName = [](const std::deque<Step>& steps)
    { return steps.empty() ? std::nullopt : std::optional(steps.back().name); };
    return {.undo = lastName(undo_), .redo = lastName(redo_)};
}

void History::reset(Session session)
{
    session_ = std::make_shared<const Session>(std::move(session));
    undo_.clear();
    redo_.clear();
    if (transaction_)
    {
        transaction_.reset();
        transactionCancelled_ = true;
    }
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
