// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

struct TabRowLayout
{
    /// In strip coordinates
    std::vector<float> tabLefts;
    std::vector<float> tabWidths;
    float stripWidth = 0.0f;
    float viewWidth = 0.0f;
    /// In row coordinates
    float addLeft = 0.0f;
    bool scrolls = false;
};

/// The add tab follows the last tab when everything fits. Otherwise it is pinned at the row's right end and the
/// strip scrolls left of it.
TabRowLayout layoutTabRow(std::span<const float> tabWidths, float addWidth, float gap, float rowWidth);

} // namespace guitarcomposer::plugin
