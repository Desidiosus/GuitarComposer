// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/PopupPlacement.h"

#include <cstdint>
#include <juce_graphics/juce_graphics.h>

namespace guitarcomposer::plugin
{

inline PopupRect popupRectOf(const juce::Rectangle<std::int32_t> area)
{
    return {.x = area.getX(), .y = area.getY(), .width = area.getWidth(), .height = area.getHeight()};
}

} // namespace guitarcomposer::plugin
