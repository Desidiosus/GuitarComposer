// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/TabRowLayout.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

TabRowLayout layoutTabRow(const std::span<const float> tabWidths, const float addWidth, const float gap,
                          const float rowWidth)
{
    TabRowLayout layout;
    layout.tabWidths.assign(tabWidths.begin(), tabWidths.end());
    float left = 0.0f;
    for (const float width : tabWidths)
    {
        layout.tabLefts.push_back(left);
        left += width + gap;
    }
    layout.stripWidth = tabWidths.empty() ? 0.0f : left - gap;
    const float fittingAddLeft = tabWidths.empty() ? 0.0f : layout.stripWidth + gap;
    layout.scrolls = fittingAddLeft + addWidth > rowWidth;
    if (layout.scrolls)
    {
        layout.addLeft = std::max(0.0f, rowWidth - addWidth);
        layout.viewWidth = std::max(0.0f, layout.addLeft - gap);
    }
    else
    {
        layout.addLeft = fittingAddLeft;
        layout.viewWidth = layout.stripWidth;
    }
    return layout;
}

} // namespace guitarcomposer::plugin
