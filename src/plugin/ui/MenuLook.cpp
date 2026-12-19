// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MenuLook.h"

#include "BinaryData.h"
#include "plugin/ui/Metrics.h"
#include "plugin/ui/Theme.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

namespace
{

const juce::Path& submenuIcon()
{
    static const auto kIcon = iconPath(BinaryData::chevron_right_svg, BinaryData::chevron_right_svgSize);
    return kIcon;
}

const juce::Path& scrollUpIcon()
{
    static const auto kIcon = []
    {
        auto icon = expandMoreIcon();
        icon.applyTransform(juce::AffineTransform::verticalFlip(1.0f));
        return icon;
    }();
    return kIcon;
}

} // namespace

MenuLook::MenuLook(const Palette& palette, const float fontScale) : palette_(palette), fontScale_(fontScale) {}

std::int32_t MenuLook::scaled(const std::int32_t pixels) const
{
    return scaledPixels(static_cast<float>(pixels), fontScale_);
}

juce::Font MenuLook::font(const FontWeight weight) const
{
    return textFontAt(fontScale_, weight);
}

juce::Rectangle<float> MenuLook::iconBox(const juce::Rectangle<std::int32_t> area) const
{
    const auto side = static_cast<float>(scaled(Metrics::kMenuIconSize));
    return area.toFloat().withSizeKeepingCentre(side, side);
}

std::int32_t MenuLook::rowHeight() const
{
    return scaled(Metrics::kMenuRowHeight);
}

std::int32_t MenuLook::separatorHeight()
{
    return 2 * Metrics::kMenuSeparatorGap + Metrics::kMenuSeparatorThickness;
}

std::int32_t MenuLook::minTileWidth() const
{
    return scaled(Metrics::kMenuMinWidth) - 2 * Metrics::kMenuInset;
}

std::int32_t MenuLook::leadWidth(const MenuRow& row) const
{
    return scaled(row.hasTickColumn ? Metrics::kMenuTickColumnWidth : Metrics::kMenuTextInset);
}

std::int32_t MenuLook::textStart(const MenuRow& row) const
{
    const auto swatch = row.hasSwatchColumn ? scaled(Metrics::kMenuSwatchSize) + scaled(Metrics::kGap) : 0;
    return leadWidth(row) + swatch;
}

std::int32_t MenuLook::shortcutRoom(const MenuRow& row) const
{
    return row.shortcut.isEmpty() ? 0 : scaled(Metrics::kMenuTextEndGap) + textWidth(font(), row.shortcut);
}

// Shortcuts sit at the tile's edge. The wider end gap leaves room for submenu arrows.
std::int32_t MenuLook::endGap(const MenuRow& row) const
{
    return scaled(row.shortcut.isEmpty() ? Metrics::kMenuTextEndGap : Metrics::kMenuTextInset);
}

std::int32_t MenuLook::rowWidth(const MenuRow& row) const
{
    return std::max(minTileWidth(), textStart(row) + textWidth(font(), row.text) + shortcutRoom(row) + endGap(row));
}

std::int32_t MenuLook::headingWidth(const juce::String& text) const
{
    const auto natural =
        scaled(Metrics::kMenuTextInset) + textWidth(font(FontWeight::Bold), text) + scaled(Metrics::kMenuTextEndGap);
    return std::max(minTileWidth(), natural);
}

void MenuLook::paintBody(juce::Graphics& g, const juce::Rectangle<std::int32_t> area) const
{
    g.setColour(palette_.barBottom);
    g.fillRect(area);
    g.setColour(palette_.popupOutline);
    g.drawRect(area, juce::roundToInt(Metrics::kOutlineWidth));
}

void MenuLook::paintRow(juce::Graphics& g, const juce::Rectangle<std::int32_t> tile, const MenuRow& row) const
{
    if (row.highlighted)
    {
        g.setColour(palette_.controlHover);
        g.fillRoundedRectangle(tile.toFloat(), Metrics::kMenuRowCornerRadius);
    }
    const auto ink = enabledColour(palette_.bone, row.enabled);
    if (row.ticked && row.hasTickColumn)
    {
        g.setColour(ink);
        fillIcon(g, checkIcon(), iconBox(tile.withWidth(leadWidth(row))));
    }
    if (row.swatch && row.hasSwatchColumn)
    {
        g.setColour(enabledColour(*row.swatch, row.enabled));
        fillSwatch(g, tile.withTrimmedLeft(leadWidth(row)).withWidth(scaled(Metrics::kMenuSwatchSize)).toFloat());
    }
    if (row.hasSubMenu)
    {
        const auto arrow = tile.withTrimmedRight(scaled(Metrics::kMenuSubmenuArrowInset))
                               .removeFromRight(scaled(Metrics::kMenuIconSize));
        g.setColour(enabledColour(row.highlighted ? palette_.bone : palette_.parchment, row.enabled));
        fillIcon(g, submenuIcon(), iconBox(arrow));
    }
    g.setFont(font());
    auto textArea = tile.withTrimmedLeft(textStart(row)).withTrimmedRight(endGap(row));
    const auto shortcutArea = textArea.removeFromRight(shortcutRoom(row));
    if (row.shortcut.isNotEmpty())
    {
        g.setColour(enabledColour(palette_.parchment, row.enabled));
        g.drawText(row.shortcut, shortcutArea, juce::Justification::centredRight, false);
    }
    g.setColour(ink);
    g.drawText(row.text, textArea, juce::Justification::centredLeft, true);
}

void MenuLook::paintHeading(juce::Graphics& g, const juce::Rectangle<std::int32_t> tile, const juce::String& text) const
{
    g.setColour(palette_.parchment);
    g.setFont(font(FontWeight::Bold));
    g.drawText(text, tile.withTrimmedLeft(scaled(Metrics::kMenuTextInset)), juce::Justification::centredLeft, true);
}

void MenuLook::paintSeparator(juce::Graphics& g, const juce::Rectangle<std::int32_t> tile) const
{
    g.setColour(palette_.menuSeparator);
    g.fillRect(tile.withSizeKeepingCentre(tile.getWidth(), Metrics::kMenuSeparatorThickness));
}

void MenuLook::paintScrollStrip(juce::Graphics& g, const juce::Rectangle<std::int32_t> strip, const bool up) const
{
    const auto outline = juce::roundToInt(Metrics::kOutlineWidth);
    g.setColour(palette_.barBottom);
    g.fillRect(strip.reduced(outline, 0));
    g.setColour(palette_.popupOutline);
    g.fillRect(up ? strip.withHeight(outline) : strip.withTop(strip.getBottom() - outline));
    g.setColour(palette_.parchment);
    fillIcon(g, up ? scrollUpIcon() : expandMoreIcon(), iconBox(strip));
}

} // namespace guitarcomposer::plugin
