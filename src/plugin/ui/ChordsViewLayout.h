// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Metrics.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

struct VerticalSpan
{
    std::int32_t top = 0;
    std::int32_t height = 0;

    [[nodiscard]] constexpr std::int32_t bottom() const { return top + height; }
};

struct ChordsViewHeights
{
    std::int32_t scaleBar = 0;
    std::int32_t section = 0;
    std::int32_t spaceAboveTabs = 0;
    std::int32_t neck = 0;
    std::int32_t chordIdeas = 0;
};

struct ChordsViewLayout
{
    VerticalSpan scalesPanel;
    VerticalSpan scaleBar;
    VerticalSpan section;
    VerticalSpan neck;
    VerticalSpan chordIdeas;
};

constexpr ChordsViewLayout layOutChordsView(const VerticalSpan content, const ChordsViewHeights& heights)
{
    const VerticalSpan neck{.top = content.bottom() - heights.neck, .height = heights.neck};
    const VerticalSpan section{.top = neck.top - Metrics::kSectionGap - heights.section, .height = heights.section};
    const std::int32_t gapAboveSection = Metrics::kSectionGap - heights.spaceAboveTabs;
    const VerticalSpan scaleBar{.top = section.top - gapAboveSection - heights.scaleBar, .height = heights.scaleBar};
    const VerticalSpan scalesPanel{.top = content.top,
                                   .height = std::max(0, scaleBar.top - Metrics::kGap - content.top)};
    const std::int32_t chordIdeasTop = std::max(content.top, scaleBar.bottom() - heights.chordIdeas);
    const VerticalSpan chordIdeas{.top = chordIdeasTop, .height = scaleBar.bottom() - chordIdeasTop};
    return {
        .scalesPanel = scalesPanel, .scaleBar = scaleBar, .section = section, .neck = neck, .chordIdeas = chordIdeas};
}

} // namespace guitarcomposer::plugin
