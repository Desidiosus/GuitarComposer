// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/History.h"

#include <memory>
#include <utility>

namespace guitarcomposer::sketch
{

History::History(Sketch sketch) : sketch_(std::make_shared<const Sketch>(std::move(sketch))) {}

const Sketch& History::sketch() const
{
    return *sketch_;
}

std::shared_ptr<const Sketch> History::shared() const
{
    return sketch_;
}

bool History::edit(const std::string_view stepName, const std::function<void(Sketch&)>& change)
{
    if (transactionCancelled_)
    {
        return false;
    }
    auto changed = std::make_shared<Sketch>(*sketch_);
    change(*changed);
    if (*changed == *sketch_)
    {
        return false;
    }
    auto before = std::exchange(sketch_, std::move(changed));
    if (!transaction_)
    {
        push({.name = std::string(stepName), .sketch = std::move(before)});
    }
    return true;
}

void History::beginTransaction(const std::string_view stepName)
{
    if (!inTransaction())
    {
        transaction_ = Step{.name = std::string(stepName), .sketch = sketch_};
    }
}

bool History::endTransaction()
{
    if (std::exchange(transactionCancelled_, false) || !transaction_)
    {
        return false;
    }
    auto started = *std::exchange(transaction_, std::nullopt);
    if (*started.sketch == *sketch_)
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

void History::reset(Sketch sketch)
{
    sketch_ = std::make_shared<const Sketch>(std::move(sketch));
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
    std::swap(sketch_, step.sketch);
    StepChange change{.section = changedSection(*step.sketch, *sketch_)};
    to.push_back(std::move(step));
    return change;
}

} // namespace guitarcomposer::sketch
