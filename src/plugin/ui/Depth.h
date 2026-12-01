// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct Palette;

/// Call from the component behind \p bar, since the shadow falls outside it.
void paintBarShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> bar);
void paintRaisedBar(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area);

} // namespace guitarcomposer::plugin
