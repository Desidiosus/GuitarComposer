// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Session.h"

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

struct AvailableDetectSources
{
    bool current = false;
    bool selected = false;
    bool all = false;

    bool operator==(const AvailableDetectSources&) const = default;
};

/// The current section never leaves the selection.
std::vector<session::SectionId> toggledSelection(std::vector<session::SectionId> selection, session::SectionId id,
                                                 session::SectionId current);
/// Always contains \p current. Resets to \p current alone when \p current was not selected.
std::vector<session::SectionId> stillSelected(const std::vector<session::SectionId>& selection,
                                              const session::Session& session, session::SectionId current);
std::vector<session::SectionId> existingSections(const std::vector<session::SectionId>& ids,
                                                 const session::Session& session);
/// A choice is offered when its sections hold a chord. AvailableDetectSources::selected also needs two or more selected
/// tabs.
AvailableDetectSources availableDetectSources(const session::Session& session, session::SectionId current,
                                              const std::vector<session::SectionId>& selection);
/// Empty means every section.
std::vector<session::SectionId> detectSections(DetectSource source, session::SectionId current,
                                               const std::vector<session::SectionId>& selection);
std::string rankingText(std::span<const std::string> sectionNames);

} // namespace guitarcomposer::plugin
