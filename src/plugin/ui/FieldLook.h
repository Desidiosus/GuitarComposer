// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Palette.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class FieldEdge : std::uint8_t
{
    Plain,
    Focus,
    Problem
};

void showFieldProblem(juce::Component& field, bool problem);
FieldEdge fieldEdgeOf(const juce::Component& field);

/// Fields leave their bottom pixel row for the lit edge under the well.
class FieldLook
{
  public:
    FieldLook(const Palette& palette, float fontScale);

    [[nodiscard]] static juce::Rectangle<float> wellArea(juce::Rectangle<float> area);
    void paintWell(juce::Graphics& g, juce::Rectangle<float> area) const;
    void paintEdge(juce::Graphics& g, juce::Rectangle<float> area, FieldEdge edge) const;
    void paintField(juce::Graphics& g, juce::Rectangle<float> area, const juce::Component& field) const;
    void paintDropdown(juce::Graphics& g, juce::Rectangle<float> area, const juce::Component& field) const;
    [[nodiscard]] juce::Rectangle<float> dropdownValueArea(juce::Rectangle<float> area) const;
    [[nodiscard]] static juce::Colour enabledColour(juce::Colour colour, bool enabled);
    [[nodiscard]] juce::Colour valueColour(bool enabled) const;
    void paintValue(juce::Graphics& g, const juce::Label& label, juce::Rectangle<float> area) const;

  private:
    [[nodiscard]] float scaled(float pixels) const;
    [[nodiscard]] juce::Rectangle<float> arrowColumn(juce::Rectangle<float> area) const;

    const Palette& palette_;
    float fontScale_;
};

} // namespace guitarcomposer::plugin
