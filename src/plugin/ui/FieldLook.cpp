// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/FieldLook.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Metrics.h"

namespace guitarcomposer::plugin
{

namespace
{

const juce::Identifier kProblemProperty{"fieldProblem"};

juce::Rectangle<float> wellOf(const juce::Rectangle<float> area)
{
    return area.withTrimmedBottom(Metrics::kOutlineWidth);
}

} // namespace

void showFieldProblem(juce::Component& field, const bool problem)
{
    if (static_cast<bool>(field.getProperties()[kProblemProperty]) == problem)
    {
        return;
    }
    field.getProperties().set(kProblemProperty, problem);
    field.repaint();
}

FieldEdge fieldEdgeOf(const juce::Component& field)
{
    if (field.getProperties()[kProblemProperty])
    {
        return FieldEdge::Problem;
    }
    return field.isEnabled() && field.hasKeyboardFocus(true) ? FieldEdge::Focus : FieldEdge::Plain;
}

FieldLook::FieldLook(const Palette& palette) : palette_(palette) {}

void FieldLook::paintWell(juce::Graphics& g, const juce::Rectangle<float> area) const
{
    paintSunkenField(g, palette_, wellOf(area));
}

void FieldLook::paintEdge(juce::Graphics& g, const juce::Rectangle<float> area, const FieldEdge edge) const
{
    if (edge == FieldEdge::Plain)
    {
        return;
    }
    const auto width = edge == FieldEdge::Problem ? Metrics::kProblemOutlineWidth : Metrics::kOutlineWidth;
    g.setColour(edge == FieldEdge::Problem ? palette_.errorRed : palette_.focus);
    g.drawRoundedRectangle(wellOf(area).reduced(width / 2), Metrics::kControlRadius - width / 2, width);
}

} // namespace guitarcomposer::plugin
