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
    float addTabLeft = 0.0f;
};

TabRowLayout layoutTabRow(std::span<const float> tabWidths, float addTabWidth, float gap, float rowWidth);
float renamedTabWidth(float tabWidth, float fieldMinWidth, float fieldInset);

} // namespace guitarcomposer::plugin
