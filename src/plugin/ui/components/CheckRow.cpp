// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/CheckRow.h"

#include "BinaryData.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

const juce::Path& checkIcon()
{
    static const auto kIcon = iconPath(BinaryData::check_svg, BinaryData::check_svgSize);
    return kIcon;
}

void strokeInside(juce::Graphics& g, const juce::Rectangle<float> area, const float radius, const float width)
{
    g.drawRoundedRectangle(area.reduced(width / 2), radius - width / 2, width);
}

} // namespace

CheckRow::CheckRow(const juce::String& label) : Button(label)
{
    setToggleable(true);
}

std::int32_t CheckRow::boxStart() const
{
    return widthForFont(*this, Metrics::kCheckRowInset);
}

std::int32_t CheckRow::boxSide() const
{
    return widthForFont(*this, Metrics::kCheckBoxSize);
}

std::int32_t CheckRow::labelStart() const
{
    return boxStart() + boxSide() + widthForFont(*this, Metrics::kCheckLabelGap);
}

std::int32_t CheckRow::preferredWidth() const
{
    return labelStart() + textWidth(textFont(*this), getButtonText()) + widthForFont(*this, Metrics::kCheckRowInset);
}

void CheckRow::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    if (isEnabled())
    {
        paintRow(g, isMouseOver);
        return;
    }
    g.beginTransparencyLayer(Metrics::kDisabledAlpha);
    paintRow(g, false);
    g.endTransparencyLayer();
}

void CheckRow::paintRow(juce::Graphics& g, const bool isMouseOver) const
{
    const auto& palette = paletteOf(*this);
    const auto row = getLocalBounds().toFloat();
    if (isMouseOver)
    {
        g.setColour(palette.controlHover);
        g.fillRoundedRectangle(row, Metrics::kControlRadius);
    }
    if (hasKeyboardFocus(false))
    {
        g.setColour(palette.focus);
        strokeInside(g, row, Metrics::kControlRadius, Metrics::kOutlineWidth);
    }
    paintBox(g, pixelGridOf(g, *this), isMouseOver);
    g.setColour(palette.bone);
    g.setFont(textFont(*this));
    g.drawText(getButtonText(), getLocalBounds().withTrimmedLeft(labelStart()), juce::Justification::centredLeft, true);
}

juce::Rectangle<float> CheckRow::boxArea(const PixelGrid& grid) const
{
    const auto side = static_cast<float>(boxSide());
    const auto y = (static_cast<float>(getHeight()) - side) / 2;
    return {grid.x(static_cast<float>(boxStart())), grid.y(y), grid.size(side), grid.size(side)};
}

void CheckRow::paintBox(juce::Graphics& g, const PixelGrid& grid, const bool isMouseOver) const
{
    const auto& palette = paletteOf(*this);
    const auto box = boxArea(grid);
    const auto edgeWidth = grid.size(Metrics::kOutlineWidth);
    if (getToggleState())
    {
        g.setColour(palette.choiceOn);
        g.fillRoundedRectangle(box, Metrics::kCheckBoxRadius);
        g.setColour(isMouseOver ? palette.onChoiceOn : palette.choiceOn);
        strokeInside(g, box, Metrics::kCheckBoxRadius, edgeWidth);
        g.setColour(palette.onChoiceOn);
        fillIcon(g, checkIcon(), box);
        return;
    }
    paintCheckBoxWell(g, palette, box);
    g.setColour(isMouseOver ? palette.parchment : palette.popupOutline);
    strokeInside(g, box, Metrics::kCheckBoxRadius, edgeWidth);
}

} // namespace guitarcomposer::plugin
