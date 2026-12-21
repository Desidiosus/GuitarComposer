// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ProjectSession.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

sketch::SectionId leftOfRemoved(const sketch::Sketch& sketch, const std::size_t removedIndex)
{
    const auto left = removedIndex > 0 ? removedIndex - 1 : 0;
    return sketch.sections[std::min(left, sketch.sections.size() - 1)].id;
}

sketch::SectionId existingOrFirst(const sketch::Sketch& sketch, const sketch::SectionId current)
{
    return sketch::indexOf(sketch, current) ? current : sketch.sections.front().id;
}

sketch::SectionId currentAfterHistory(const sketch::Sketch& sketch, const sketch::SectionId current,
                                      const std::optional<sketch::ChangedSection>& changed)
{
    if (!changed)
    {
        return existingOrFirst(sketch, current);
    }
    if (sketch::indexOf(sketch, changed->id))
    {
        return changed->id;
    }
    return leftOfRemoved(sketch, changed->index);
}

} // namespace

ProjectSession::ProjectSession(sketch::Sketch sketch)
    : history_(std::move(sketch)), current_(history_.sketch().sections.front().id)
{
}

const sketch::Section& ProjectSession::currentSection() const
{
    const auto& sections = history_.sketch().sections;
    return sections[*sketch::indexOf(history_.sketch(), current_)];
}

bool ProjectSession::open(const sketch::SectionId id)
{
    if (id == current_ || !sketch::indexOf(history_.sketch(), id))
    {
        return false;
    }
    current_ = id;
    return true;
}

bool ProjectSession::edit(const std::string_view stepName, const std::function<void(sketch::Sketch&)>& change)
{
    const auto currentIndex = *sketch::indexOf(history_.sketch(), current_);
    if (!history_.edit(stepName, change))
    {
        return false;
    }
    if (!sketch::indexOf(history_.sketch(), current_))
    {
        current_ = leftOfRemoved(history_.sketch(), currentIndex);
    }
    return true;
}

bool ProjectSession::undo()
{
    return openAfterUndoOrRedo(history_.undo());
}

bool ProjectSession::redo()
{
    return openAfterUndoOrRedo(history_.redo());
}

bool ProjectSession::openAfterUndoOrRedo(const std::optional<sketch::StepChange>& change)
{
    if (!change)
    {
        return false;
    }
    current_ = currentAfterHistory(history_.sketch(), current_, change->section);
    return true;
}

void ProjectSession::reset(sketch::Sketch sketch, const sketch::SectionId current)
{
    history_.reset(std::move(sketch));
    current_ = existingOrFirst(history_.sketch(), current);
}

} // namespace guitarcomposer::plugin
