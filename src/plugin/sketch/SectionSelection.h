// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

enum class DetectSource : std::uint8_t
{
    Current,
    Selected,
    All
};

struct DetectChoices
{
    bool current = false;
    bool selected = false;
    bool all = false;

    bool operator==(const DetectChoices&) const = default;
};

/// The open tab never leaves the selection.
std::vector<sketch::SectionId> toggledSelection(std::vector<sketch::SectionId> selection, sketch::SectionId id,
                                                sketch::SectionId open);
/// Always contains \p open. Resets to \p open alone when \p open was not selected.
std::vector<sketch::SectionId> stillSelected(const std::vector<sketch::SectionId>& selection,
                                             const sketch::Sketch& sketch, sketch::SectionId open);
std::vector<sketch::SectionId> existingSections(const std::vector<sketch::SectionId>& ids,
                                                const sketch::Sketch& sketch);
/// A choice is offered when its sections hold a chord. DetectChoices::selected also needs two or more selected tabs.
DetectChoices detectChoices(const sketch::Sketch& sketch, sketch::SectionId open,
                            const std::vector<sketch::SectionId>& selection);
/// Empty means every section.
std::vector<sketch::SectionId> detectSections(DetectSource source, sketch::SectionId open,
                                              const std::vector<sketch::SectionId>& selection);
std::string rankedByText(std::span<const std::string> sectionNames);

} // namespace guitarcomposer::plugin
