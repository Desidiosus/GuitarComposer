// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/TabRowLayout.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

TabRowLayout layoutTabRow(const std::span<const float> tabWidths, const float addTabWidth, const float gap,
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
    // The add tab's left edge when it fits right after the last tab.
    // When it doesn't fit, it sticks to the row's right edge and the tabs scroll.
    const float afterTabsLeft = tabWidths.empty() ? 0.0f : layout.stripWidth + gap;
    if (afterTabsLeft + addTabWidth > rowWidth)
    {
        layout.addTabLeft = std::max(0.0f, rowWidth - addTabWidth);
        layout.viewWidth = std::max(0.0f, layout.addTabLeft - gap);
    }
    else
    {
        layout.addTabLeft = afterTabsLeft;
        layout.viewWidth = layout.stripWidth;
    }
    return layout;
}

float renamedTabWidth(const float tabWidth, const float fieldMinWidth, const float fieldInset)
{
    return std::max(tabWidth, fieldMinWidth + 2 * fieldInset);
}

} // namespace guitarcomposer::plugin
