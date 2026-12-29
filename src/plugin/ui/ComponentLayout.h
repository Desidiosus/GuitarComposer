// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

inline void layOutWithChildren(juce::Component& component)
{
    component.resized();
    for (auto* child : component.getChildren())
    {
        layOutWithChildren(*child);
    }
}

} // namespace guitarcomposer::plugin
