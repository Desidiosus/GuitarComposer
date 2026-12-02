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
    explicit FieldLook(const Palette& palette);

    void paintWell(juce::Graphics& g, juce::Rectangle<float> area) const;
    void paintEdge(juce::Graphics& g, juce::Rectangle<float> area, FieldEdge edge) const;

  private:
    const Palette& palette_;
};

} // namespace guitarcomposer::plugin
