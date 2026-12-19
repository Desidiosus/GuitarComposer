// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Metrics.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

struct SketchBand
{
    std::int32_t top = 0;
    std::int32_t height = 0;

    [[nodiscard]] constexpr std::int32_t bottom() const { return top + height; }
};

struct SketchHeights
{
    std::int32_t scaleBar = 0;
    std::int32_t section = 0;
    std::int32_t spaceAboveTabs = 0;
    std::int32_t neck = 0;
    std::int32_t chordIdeas = 0;
};

struct SketchLayout
{
    SketchBand work;
    SketchBand scaleBar;
    SketchBand section;
    SketchBand neck;
    SketchBand chordIdeas;
};

constexpr SketchLayout layOutSketch(const SketchBand content, const SketchHeights& heights)
{
    const SketchBand neck{.top = content.bottom() - heights.neck, .height = heights.neck};
    const SketchBand section{.top = neck.top - Metrics::kSectionGap - heights.section, .height = heights.section};
    const std::int32_t gapAboveSection = Metrics::kSectionGap - heights.spaceAboveTabs;
    const SketchBand scaleBar{.top = section.top - gapAboveSection - heights.scaleBar, .height = heights.scaleBar};
    const SketchBand work{.top = content.top, .height = std::max(0, scaleBar.top - Metrics::kGap - content.top)};
    const std::int32_t chordIdeasTop = std::max(content.top, scaleBar.bottom() - heights.chordIdeas);
    const SketchBand chordIdeas{.top = chordIdeasTop, .height = scaleBar.bottom() - chordIdeasTop};
    return {.work = work, .scaleBar = scaleBar, .section = section, .neck = neck, .chordIdeas = chordIdeas};
}

} // namespace guitarcomposer::plugin
