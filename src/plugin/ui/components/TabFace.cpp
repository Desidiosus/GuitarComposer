// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TabFace.h"

#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kHoveredFillMix = 0.5f;

juce::Colour nameColour(const Palette& palette, const TabLook look)
{
    switch (look)
    {
    case TabLook::Open:
    case TabLook::Hovered:
        return palette.text;
    case TabLook::Selected:
        return palette.onSelectedRow;
    case TabLook::Closed:
        return palette.secondaryText;
    }
    std::unreachable();
}

} // namespace

juce::Rectangle<float> tabShapeArea(const juce::Rectangle<float> bounds, const TabLook look)
{
    if (look == TabLook::Open)
    {
        return bounds.withBottom(bounds.getBottom() + static_cast<float>(Metrics::kOpenTabOverlap));
    }
    return bounds.withTrimmedBottom(Metrics::kOutlineWidth);
}

juce::Path topRoundedTab(const juce::Rectangle<float> area)
{
    auto path = topRoundedEdge(area);
    path.closeSubPath();
    return path;
}

juce::Rectangle<float> tabOutlineArea(const juce::Rectangle<float> area, const float lineWidth)
{
    return area.reduced(lineWidth / 2, 0.0f).withTrimmedTop(lineWidth / 2);
}

juce::Colour tabFill(const Palette& palette, const TabLook look)
{
    switch (look)
    {
    case TabLook::Open:
        return palette.surfaceTop;
    case TabLook::Selected:
        return palette.selectedRow;
    case TabLook::Closed:
        return palette.closedTab;
    case TabLook::Hovered:
        return palette.closedTab.interpolatedWith(palette.surfaceTop, kHoveredFillMix);
    }
    std::unreachable();
}

void paintTabFace(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area, const TabLook look,
                  const float lineWidth)
{
    g.setColour(tabFill(palette, look));
    g.fillPath(topRoundedTab(area));
    if (look != TabLook::Open)
    {
        g.setColour(look == TabLook::Selected ? palette.secondaryText : palette.tabLine);
        g.strokePath(topRoundedEdge(tabOutlineArea(area, lineWidth)), juce::PathStrokeType(lineWidth));
    }
}

void paintTabName(juce::Graphics& g, const juce::Component& component, const juce::String& name,
                  const juce::Rectangle<float> area, const TabLook look)
{
    g.setColour(nameColour(paletteOf(component), look));
    g.setFont(look == TabLook::Open ? boldFont(component) : textFont(component));
    g.drawText(name, area, juce::Justification::centred, true);
}

} // namespace guitarcomposer::plugin
