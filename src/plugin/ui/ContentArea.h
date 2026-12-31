// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Metrics.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

inline juce::Rectangle<std::int32_t> viewContentArea(const juce::Rectangle<std::int32_t> viewBounds)
{
    return viewBounds.reduced(Metrics::kGutter, 0).withTrimmedBottom(Metrics::kGap);
}

inline juce::Rectangle<std::int32_t> sectionPanelContentArea(const juce::Rectangle<std::int32_t> panelArea)
{
    return panelArea.reduced(Metrics::kGutter);
}

} // namespace guitarcomposer::plugin
