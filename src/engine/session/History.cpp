// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/History.h"

#include <cstddef>
#include <memory>
#include <ranges>
#include <utility>

namespace guitarcomposer::session
{

namespace
{

Section withTriedChords(const Section& original, const Section& sectionWithTriedChords, const Section& changed)
{
    auto result = changed;
    for (const auto& [index, slot, triedSlot] :
         std::views::zip(std::views::iota(std::size_t{0}), original.slots, sectionWithTriedChords.slots))
    {
        if (triedSlot.chord == slot.chord)
        {
            continue;
        }
        if (const auto changedSlot = slotAfterChange(original, changed, index))
        {
            result.slots[*changedSlot].chord = triedSlot.chord;
        }
    }
    return result;
}

Session withTriedChords(const Session& original, const Session& sessionWithTriedChords, const Session& changed)
{
    auto result = changed;
    for (const auto& [section, triedSection] : std::views::zip(original.sections, sessionWithTriedChords.sections))
    {
        if (const auto index = indexOf(changed, section.id))
        {
            result.sections[*index] = withTriedChords(section, triedSection, changed.sections[*index]);
        }
    }
    return result;
}

} // namespace

History::History(Session session) : session_(std::make_shared<const Session>(std::move(session))) {}

const Session& History::session() const
{
    return *shared();
}

std::shared_ptr<const Session> History::shared() const
{
    return stepWithEditToCancel_ ? stepWithEditToCancel_->session : session_;
}

void History::changeSession(std::shared_ptr<const Session>& session, const std::function<void(Session&)>& change)
{
    auto changed = std::make_shared<Session>(*session);
    change(*changed);
    if (*changed != *session)
    {
        session = std::move(changed);
    }
}

void History::edit(const std::string_view stepName, const std::function<void(Session&)>& change)
{
    startPendingEdit(stepName, PendingEditKind::KeptAtEnd);
    changePendingEdit(PendingEditKind::KeptAtEnd, change);
    endPendingEdit(PendingEditKind::KeptAtEnd);
}

void History::startPendingEdit(const std::string_view stepName, const PendingEditKind kind)
{
    endPendingEdit(kind);
    auto& started = kind == PendingEditKind::KeptAtEnd ? stepBeforeEditToKeep_ : stepWithEditToCancel_;
    started = Step{.name = std::string(stepName), .session = session_};
}

void History::changePendingEdit(const PendingEditKind kind, const std::function<void(Session&)>& change)
{
    if (!hasPendingEdit(kind))
    {
        return;
    }
    if (kind == PendingEditKind::KeptAtEnd)
    {
        changeSession(session_, change);
    }
    if (stepWithEditToCancel_)
    {
        changeSession(stepWithEditToCancel_->session, change);
        endEditToCancelIfUnchanged();
    }
}

void History::endEditToCancelIfUnchanged()
{
    if (*stepWithEditToCancel_->session == *session_)
    {
        stepWithEditToCancel_.reset();
    }
}

void History::endPendingEdit(const PendingEditKind kind)
{
    if (!hasPendingEdit(kind))
    {
        return;
    }
    if (kind == PendingEditKind::KeptAtEnd)
    {
        pushIfChanged(*std::exchange(stepBeforeEditToKeep_, std::nullopt));
        return;
    }
    stepWithEditToCancel_.reset();
}

void History::keepEditInsteadOfCancelling()
{
    if (!stepWithEditToCancel_)
    {
        return;
    }
    endPendingEdit(PendingEditKind::KeptAtEnd);
    auto step = *std::exchange(stepWithEditToCancel_, std::nullopt);
    std::swap(session_, step.session);
    pushIfChanged(std::move(step));
}

bool History::hasPendingEdit(const PendingEditKind kind) const
{
    return kind == PendingEditKind::KeptAtEnd ? stepBeforeEditToKeep_.has_value() : stepWithEditToCancel_.has_value();
}

const Session& History::sessionToSave() const
{
    return *session_;
}

std::shared_ptr<const Session> History::committedSession() const
{
    return stepBeforeEditToKeep_ ? stepBeforeEditToKeep_->session : session_;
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

void History::pushIfChanged(Step before)
{
    if (*before.session != *session_)
    {
        push(std::move(before));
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
    if (stepBeforeEditToKeep_ || from.empty())
    {
        return std::nullopt;
    }
    auto step = std::move(from.back());
    from.pop_back();
    std::swap(session_, step.session);
    if (stepWithEditToCancel_)
    {
        stepWithEditToCancel_->session =
            std::make_shared<const Session>(withTriedChords(*step.session, *stepWithEditToCancel_->session, *session_));
        endEditToCancelIfUnchanged();
    }
    StepChange change{.section = changedSection(*step.session, *session_)};
    to.push_back(std::move(step));
    return change;
}

} // namespace guitarcomposer::session
