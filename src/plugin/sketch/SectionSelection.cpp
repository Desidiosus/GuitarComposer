// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/SectionSelection.h"

#include "engine/text/Join.h"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::size_t kMinSelectedToDetect = 2;

bool exists(const sketch::Sketch& sketch, const sketch::SectionId id)
{
    return sketch::indexOf(sketch, id).has_value();
}

bool anyChordIn(const sketch::Sketch& sketch, const std::vector<sketch::SectionId>& ids)
{
    return std::ranges::any_of(sketch.sections, [&ids](const sketch::Section& section)
                               { return sketch::isIncluded(section, ids) && sketch::hasChords(section); });
}

} // namespace

std::vector<sketch::SectionId> toggledSelection(std::vector<sketch::SectionId> selection, const sketch::SectionId id,
                                                const sketch::SectionId current)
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

std::vector<sketch::SectionId> stillSelected(const std::vector<sketch::SectionId>& selection,
                                             const sketch::Sketch& sketch, const sketch::SectionId current)
{
    if (!std::ranges::contains(selection, current))
    {
        return {current};
    }
    return existingSections(selection, sketch);
}

std::vector<sketch::SectionId> existingSections(const std::vector<sketch::SectionId>& ids, const sketch::Sketch& sketch)
{
    return ids | std::views::filter([&sketch](const sketch::SectionId id) { return exists(sketch, id); }) |
           std::ranges::to<std::vector>();
}

AvailableDetectSources availableDetectSources(const sketch::Sketch& sketch, const sketch::SectionId current,
                                              const std::vector<sketch::SectionId>& selection)
{
    return {.current = anyChordIn(sketch, {current}),
            .selected = selection.size() >= kMinSelectedToDetect && anyChordIn(sketch, selection),
            .all = anyChordIn(sketch, {})};
}

std::vector<sketch::SectionId> detectSections(const DetectSource source, const sketch::SectionId current,
                                              const std::vector<sketch::SectionId>& selection)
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
