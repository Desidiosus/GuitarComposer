// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/Project.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

session::SectionId leftOfRemoved(const session::Session& session, const std::size_t removedIndex)
{
    const auto left = removedIndex > 0 ? removedIndex - 1 : 0;
    return session.sections[std::min(left, session.sections.size() - 1)].id;
}

session::SectionId existingOrFirst(const session::Session& session, const session::SectionId current)
{
    return session::indexOf(session, current) ? current : session.sections.front().id;
}

session::SectionId currentAfterHistory(const session::Session& session, const session::SectionId current,
                                       const std::optional<session::ChangedSection>& changed)
{
    if (!changed)
    {
        return existingOrFirst(session, current);
    }
    if (session::indexOf(session, changed->id))
    {
        return changed->id;
    }
    return leftOfRemoved(session, changed->index);
}

} // namespace

Project::Project(session::Session session)
    : history_(std::move(session)), current_(history_.session().sections.front().id)
{
}

const session::Section& Project::currentSection() const
{
    const auto& sections = history_.session().sections;
    return sections[*session::indexOf(history_.session(), current_)];
}

bool Project::open(const session::SectionId id)
{
    if (id == current_ || !session::indexOf(history_.session(), id))
    {
        return false;
    }
    history_.endPendingEdit(session::PendingEditKind::CancelledAtEnd);
    current_ = id;
    return true;
}

bool Project::edit(const std::string_view stepName, const std::function<void(session::Session&)>& change)
{
    const auto currentIndex = *session::indexOf(history_.session(), current_);
    if (!history_.edit(stepName, change))
    {
        return false;
    }
    if (!session::indexOf(history_.session(), current_))
    {
        current_ = leftOfRemoved(history_.session(), currentIndex);
    }
    return true;
}

bool Project::changePendingEdit(const session::PendingEditKind kind,
                                const std::function<void(session::Section&)>& change)
{
    return history_.changePendingEdit(kind, [this, &change](session::Session& session)
                                      { change(session.sections[*session::indexOf(session, current_)]); });
}

bool Project::undo()
{
    return openAfterUndoOrRedo(history_.undo());
}

bool Project::redo()
{
    return openAfterUndoOrRedo(history_.redo());
}

bool Project::openAfterUndoOrRedo(const std::optional<session::StepChange>& change)
{
    if (!change)
    {
        return false;
    }
    current_ = currentAfterHistory(history_.session(), current_, change->section);
    return true;
}

void Project::reset(session::Session session, const session::SectionId current)
{
    history_.reset(std::move(session));
    current_ = existingOrFirst(history_.session(), current);
}

} // namespace guitarcomposer::plugin
