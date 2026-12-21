// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct Palette;

/// Includes \p surface itself.
juce::Rectangle<float> surfaceShadowArea(juce::Rectangle<float> surface);
/// Call from the component behind \p surface, since the shadow falls outside it.
void paintSurfaceShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> surface);
void paintRaisedSurface(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area);
/// Rounds only the left corners. Its shadow falls to the right, outside \p panel.
void paintSidePanel(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> panel);

/// Includes \p popup itself.
juce::Rectangle<float> popupShadowArea(juce::Rectangle<float> popup);
void paintPopupShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> popup);

/// Also draws a highlight in the pixel row below \p neck.
void paintSunkenNeck(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> neck);
void paintNeckShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> neck);
/// Also draws a highlight in the pixel row below \p field.
void paintSunkenField(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> field);
/// Rounds the ends of \p track fully. Also draws a highlight in the pixel row below it.
void paintSunkenTrack(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> track, juce::Colour fill);
/// Leaves the outline of \p box to the caller.
void paintSunkenCheckBox(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> box);
/// Where paintRaisedFill(), paintSelectedSegment() and paintRaisedKnob() draw their shadow around \p area.
juce::Rectangle<float> smallShadowArea(juce::Rectangle<float> area);
void paintRaisedFill(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, juce::Colour fill);
/// Call from the component behind \p button, since the shadow falls outside it.
void paintHeaderButtonShadow(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> button);
void paintHeaderButtonFill(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> button, juce::Colour fill);
void paintPressedHeaderButtonFill(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> button,
                                  juce::Colour fill);
void paintSelectedSegment(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> segment);
void paintRaisedKnob(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> knob, juce::Colour fill);

} // namespace guitarcomposer::plugin
