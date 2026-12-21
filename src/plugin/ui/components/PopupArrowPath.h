// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/PopupPlacement.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

juce::Path popupArrowPath(juce::Rectangle<float> body, PopupArrow arrow);

} // namespace guitarcomposer::plugin
