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

sketch::SectionId stillOpen(const sketch::Sketch& sketch, const sketch::SectionId open)
{
    return sketch::indexOf(sketch, open) ? open : sketch.sections.front().id;
}

sketch::SectionId openAfterHistory(const sketch::Sketch& sketch, const sketch::SectionId open,
                                   const std::optional<sketch::ChangedSection>& changed)
{
    if (!changed)
    {
        return stillOpen(sketch, open);
    }
    if (sketch::indexOf(sketch, changed->id))
    {
        return changed->id;
    }
    return leftOfRemoved(sketch, changed->index);
}

} // namespace

ProjectSession::ProjectSession(sketch::Sketch sketch)
    : history_(std::move(sketch)), open_(history_.sketch().sections.front().id)
{
}

const sketch::Section& ProjectSession::sectionOpen() const
{
    const auto& current = history_.sketch();
    return current.sections[*sketch::indexOf(current, open_)];
}

bool ProjectSession::open(const sketch::SectionId id)
{
    if (id == open_ || !sketch::indexOf(history_.sketch(), id))
    {
        return false;
    }
    open_ = id;
    return true;
}

bool ProjectSession::edit(const std::string_view stepName, const std::function<void(sketch::Sketch&)>& change)
{
    const auto openIndex = *sketch::indexOf(history_.sketch(), open_);
    if (!history_.edit(stepName, change))
    {
        return false;
    }
    if (!sketch::indexOf(history_.sketch(), open_))
    {
        open_ = leftOfRemoved(history_.sketch(), openIndex);
    }
    return true;
}

bool ProjectSession::undo()
{
    return openAfterTravel(history_.undo());
}

bool ProjectSession::redo()
{
    return openAfterTravel(history_.redo());
}

bool ProjectSession::openAfterTravel(const std::optional<sketch::Travelled>& travelled)
{
    if (!travelled)
    {
        return false;
    }
    open_ = openAfterHistory(history_.sketch(), open_, travelled->section);
    return true;
}

void ProjectSession::reset(sketch::Sketch sketch, const sketch::SectionId open)
{
    history_.reset(std::move(sketch));
    open_ = stillOpen(history_.sketch(), open);
}

} // namespace guitarcomposer::plugin
