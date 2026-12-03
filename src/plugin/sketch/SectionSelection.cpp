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
                               { return sketch::isChosen(section, ids) && sketch::hasChords(section); });
}

} // namespace

std::vector<sketch::SectionId> toggledSelection(std::vector<sketch::SectionId> selection, const sketch::SectionId id,
                                                const sketch::SectionId open)
{
    if (id == open)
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
                                             const sketch::Sketch& sketch, const sketch::SectionId open)
{
    if (!std::ranges::contains(selection, open))
    {
        return {open};
    }
    return existingSections(selection, sketch);
}

std::vector<sketch::SectionId> existingSections(const std::vector<sketch::SectionId>& ids, const sketch::Sketch& sketch)
{
    return ids | std::views::filter([&sketch](const sketch::SectionId id) { return exists(sketch, id); }) |
           std::ranges::to<std::vector>();
}

DetectChoices detectChoices(const sketch::Sketch& sketch, const sketch::SectionId open,
                            const std::vector<sketch::SectionId>& selection)
{
    return {.current = anyChordIn(sketch, {open}),
            .selected = selection.size() >= kMinSelectedToDetect && anyChordIn(sketch, selection),
            .all = anyChordIn(sketch, {})};
}

std::vector<sketch::SectionId> detectSections(const DetectSource source, const sketch::SectionId open,
                                              const std::vector<sketch::SectionId>& selection)
{
    switch (source)
    {
    case DetectSource::Current:
        return {open};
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
