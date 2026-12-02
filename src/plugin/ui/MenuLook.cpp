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

const juce::Path& tickIcon()
{
    static const auto kIcon = iconPath(BinaryData::check_svg, BinaryData::check_svgSize);
    return kIcon;
}

const juce::Path& submenuIcon()
{
    static const auto kIcon = iconPath(BinaryData::chevron_right_svg, BinaryData::chevron_right_svgSize);
    return kIcon;
}

const juce::Path& scrollDownIcon()
{
    static const auto kIcon = iconPath(BinaryData::expand_more_svg, BinaryData::expand_more_svgSize);
    return kIcon;
}

const juce::Path& scrollUpIcon()
{
    static const auto kIcon = []
    {
        auto icon = scrollDownIcon();
        icon.applyTransform(juce::AffineTransform::verticalFlip(1.0f));
        return icon;
    }();
    return kIcon;
}

} // namespace

MenuLook::MenuLook(const Palette& palette, const float fontScale) : palette_(palette), fontScale_(fontScale) {}

std::int32_t MenuLook::scaled(const std::int32_t pixels) const
{
    return juce::roundToInt(static_cast<float>(pixels) * fontScale_);
}

juce::Font MenuLook::font(const FontWeight weight) const
{
    return fontOf(Metrics::kFontSize * fontScale_, weight);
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

std::int32_t MenuLook::rowWidth(const MenuRow& row) const
{
    return std::max(minTileWidth(), textStart(row) + textWidth(font(), row.text) + scaled(Metrics::kMenuTextEndGap));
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
    const auto alpha = row.enabled ? 1.0f : Metrics::kDisabledAlpha;
    const auto ink = palette_.bone.withMultipliedAlpha(alpha);
    if (row.ticked && row.hasTickColumn)
    {
        g.setColour(ink);
        fillIcon(g, tickIcon(), iconBox(tile.withWidth(leadWidth(row))));
    }
    if (row.swatch && row.hasSwatchColumn)
    {
        g.setColour(row.swatch->withMultipliedAlpha(alpha));
        fillSwatch(g, tile.withTrimmedLeft(leadWidth(row)).withWidth(scaled(Metrics::kMenuSwatchSize)).toFloat());
    }
    if (row.hasSubMenu)
    {
        const auto arrow = tile.withTrimmedRight(scaled(Metrics::kMenuSubmenuArrowInset))
                               .removeFromRight(scaled(Metrics::kMenuIconSize));
        g.setColour((row.highlighted ? palette_.bone : palette_.parchment).withMultipliedAlpha(alpha));
        fillIcon(g, submenuIcon(), iconBox(arrow));
    }
    g.setColour(ink);
    g.setFont(font());
    g.drawText(row.text, tile.withTrimmedLeft(textStart(row)).withTrimmedRight(scaled(Metrics::kMenuTextEndGap)),
               juce::Justification::centredLeft, true);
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
    fillIcon(g, up ? scrollUpIcon() : scrollDownIcon(), iconBox(strip));
}

} // namespace guitarcomposer::plugin
