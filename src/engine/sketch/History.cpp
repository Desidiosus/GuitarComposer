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
    if (gestureCancelled_)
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
    if (!gesture_)
    {
        push({.name = std::string(stepName), .sketch = std::move(before)});
    }
    return true;
}

void History::beginGesture(const std::string_view stepName)
{
    if (!inGesture())
    {
        gesture_ = Step{.name = std::string(stepName), .sketch = sketch_};
    }
}

bool History::endGesture()
{
    if (std::exchange(gestureCancelled_, false) || !gesture_)
    {
        return false;
    }
    auto started = *std::exchange(gesture_, std::nullopt);
    if (*started.sketch == *sketch_)
    {
        return false;
    }
    push(std::move(started));
    return true;
}

bool History::inGesture() const
{
    return gesture_.has_value() || gestureCancelled_;
}

std::optional<Travelled> History::undo()
{
    return travel(undo_, redo_);
}

std::optional<Travelled> History::redo()
{
    return travel(redo_, undo_);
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
    if (gesture_)
    {
        gesture_.reset();
        gestureCancelled_ = true;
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

std::optional<Travelled> History::travel(std::deque<Step>& from, std::deque<Step>& to)
{
    if (inGesture() || from.empty())
    {
        return std::nullopt;
    }
    auto step = std::move(from.back());
    from.pop_back();
    std::swap(sketch_, step.sketch);
    Travelled travelled{.section = changedSection(*step.sketch, *sketch_)};
    to.push_back(std::move(step));
    return travelled;
}

} // namespace guitarcomposer::sketch
