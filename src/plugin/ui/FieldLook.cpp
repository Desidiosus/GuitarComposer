// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/FieldLook.h"

#include "BinaryData.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Metrics.h"
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

namespace
{

const juce::Identifier kProblemProperty{"fieldProblem"};

const juce::Path& arrowIcon()
{
    static const auto kIcon = iconPath(BinaryData::expand_more_svg, BinaryData::expand_more_svgSize);
    return kIcon;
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

FieldLook::FieldLook(const Palette& palette, const float fontScale) : palette_(palette), fontScale_(fontScale) {}

juce::Rectangle<float> FieldLook::wellArea(const juce::Rectangle<float> area)
{
    return area.withTrimmedBottom(Metrics::kOutlineWidth);
}

float FieldLook::scaled(const float pixels) const
{
    return static_cast<float>(scaledPixels(pixels, fontScale_));
}

void FieldLook::paintWell(juce::Graphics& g, const juce::Rectangle<float> area) const
{
    paintSunkenField(g, palette_, wellArea(area));
}

void FieldLook::paintEdge(juce::Graphics& g, const juce::Rectangle<float> area, const FieldEdge edge) const
{
    if (edge == FieldEdge::Plain)
    {
        return;
    }
    const auto width = edge == FieldEdge::Problem ? Metrics::kProblemOutlineWidth : Metrics::kOutlineWidth;
    g.setColour(edge == FieldEdge::Problem ? palette_.errorRed : palette_.focus);
    g.drawRoundedRectangle(wellArea(area).reduced(width / 2), Metrics::kControlRadius - width / 2, width);
}

void FieldLook::paintField(juce::Graphics& g, const juce::Rectangle<float> area, const juce::Component& field) const
{
    paintWell(g, area);
    paintEdge(g, area, fieldEdgeOf(field));
}

juce::Rectangle<float> FieldLook::arrowColumn(const juce::Rectangle<float> area) const
{
    return wellArea(area)
        .withTrimmedRight(scaled(Metrics::kFieldInset))
        .removeFromRight(scaled(Metrics::kDropdownArrowWidth));
}

void FieldLook::paintDropdown(juce::Graphics& g, const juce::Rectangle<float> area, const juce::Component& field) const
{
    paintField(g, area, field);
    const auto side = scaled(Metrics::kIconSize * Metrics::kIconCanvasScale);
    g.setColour(valueColour(field.isEnabled()));
    fillIcon(g, arrowIcon(), arrowColumn(area).withSizeKeepingCentre(side, side));
}

juce::Rectangle<float> FieldLook::dropdownValueArea(const juce::Rectangle<float> area) const
{
    return wellArea(area)
        .withTrimmedLeft(Metrics::kOutlineWidth + scaled(Metrics::kFieldInset))
        .withRight(arrowColumn(area).getX());
}

juce::Colour FieldLook::enabledColour(const juce::Colour colour, const bool enabled)
{
    return colour.withMultipliedAlpha(enabled ? 1.0f : Metrics::kDisabledAlpha);
}

juce::Colour FieldLook::valueColour(const bool enabled) const
{
    return enabledColour(palette_.bone, enabled);
}

void FieldLook::paintValue(juce::Graphics& g, const juce::Label& label, const juce::Rectangle<float> area) const
{
    g.setColour(valueColour(label.isEnabled()));
    g.setFont(label.getFont());
    g.drawText(label.getText(), area, label.getJustificationType(), true);
}

} // namespace guitarcomposer::plugin
