// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct Palette;

/// Includes \p bar itself.
juce::Rectangle<float> barShadowArea(juce::Rectangle<float> bar);
/// Call from the component behind \p bar, since the shadow falls outside it.
void paintBarShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> bar);
void paintRaisedBar(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area);
/// Rounds only the left corners. Its shadow falls to the right, outside \p panel.
void paintSidePanel(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> panel);

/// Includes \p popup itself.
juce::Rectangle<float> popupShadowArea(juce::Rectangle<float> popup);
void paintPopupShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> popup);

/// Also draws a lit edge in the pixel row below \p neck.
void paintSunkenNeck(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> neck);
void paintNeckShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> neck);
/// Also draws a lit edge in the pixel row below \p field.
void paintSunkenField(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> field);
/// Rounds the ends of \p track fully. Also draws a lit edge in the pixel row below it.
void paintSunkenTrack(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> track, juce::Colour fill);
/// Leaves the outline of \p box to the caller.
void paintCheckBoxWell(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> box);
/// The shadow reaches 1 pixel to the sides of \p area and 2 pixels below it.
void paintFingertip(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, juce::Colour fill);
/// The shadow reaches 1 pixel to the sides of \p tile and 2 pixels below it.
void paintChosenTile(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> tile);
/// The shadow reaches 1 pixel to the sides of \p knob and 2 pixels below it.
void paintRaisedKnob(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> knob, juce::Colour fill);

} // namespace guitarcomposer::plugin
