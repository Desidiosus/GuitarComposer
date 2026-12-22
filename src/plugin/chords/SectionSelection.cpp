// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/SectionSelection.h"

#include "engine/text/Join.h"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::size_t kMinSelectedToDetect = 2;

bool exists(const session::Session& session, const session::SectionId id)
{
    return session::indexOf(session, id).has_value();
}

bool anyChordIn(const session::Session& session, const std::vector<session::SectionId>& ids)
{
    return std::ranges::any_of(session.sections, [&ids](const session::Section& section)
                               { return session::isIncluded(section, ids) && session::hasChords(section); });
}

} // namespace

std::vector<session::SectionId> toggledSelection(std::vector<session::SectionId> selection, const session::SectionId id,
                                                 const session::SectionId current)
{
    if (id == current)
    {
        return selection;
    }
    if (const auto found = std::ranges::find(selection, id); found != selection.end())
    {
        selection.erase(found);
    }
    else
    {
        selection.push_back(id);
    }
    return selection;
}

std::vector<session::SectionId> stillSelected(const std::vector<session::SectionId>& selection,
                                              const session::Session& session, const session::SectionId current)
{
    if (!std::ranges::contains(selection, current))
    {
        return {current};
    }
    return existingSections(selection, session);
}

std::vector<session::SectionId> existingSections(const std::vector<session::SectionId>& ids,
                                                 const session::Session& session)
{
    return ids | std::views::filter([&session](const session::SectionId id) { return exists(session, id); }) |
           std::ranges::to<std::vector>();
}

AvailableDetectSources availableDetectSources(const session::Session& session, const session::SectionId current,
                                              const std::vector<session::SectionId>& selection)
{
    return {.current = anyChordIn(session, {current}),
            .selected = selection.size() >= kMinSelectedToDetect && anyChordIn(session, selection),
            .all = anyChordIn(session, {})};
}

std::vector<session::SectionId> detectSections(const DetectSource source, const session::SectionId current,
                                               const std::vector<session::SectionId>& selection)
{
    switch (source)
    {
    case DetectSource::Current:
        return {current};
    case DetectSource::Selected:
        return selection;
    case DetectSource::All:
        return {};
    }
    return {};
}

std::string rankingText(const std::span<const std::string> sectionNames)
{
    if (sectionNames.empty())
    {
        return "Best fit for all sections";
    }
    return "Best fit for " + text::joined(sectionNames, ", ");
}

} // namespace guitarcomposer::plugin
