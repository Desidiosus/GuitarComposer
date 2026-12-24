// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/session/Session.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct ScaleRankingSource
{
    /// Empty means every section.
    std::vector<session::SectionId> sections;
    /// When set, the scales are ranked by these chords only.
    std::optional<std::vector<progression::Chord>> recordedChords;

    bool operator==(const ScaleRankingSource&) const = default;
};

std::vector<progression::Chord> scaleRankingChords(const ScaleRankingSource& rankingSource,
                                                   const session::Session& session);
std::string sectionsRankingText(std::span<const std::string> sectionNames);
std::string recordedChordsRankingText(std::span<const progression::Chord> chords);

} // namespace guitarcomposer::plugin
