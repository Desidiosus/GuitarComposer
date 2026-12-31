// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MenuLook.h"

#include "BinaryData.h"
#include "plugin/ui/FontScale.h"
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

std::int32_t MenuLook::minRowWidth() const
{
    return scaled(Metrics::kMenuMinWidth) - 2 * Metrics::kMenuInset;
}

std::int32_t MenuLook::leadingColumnWidth(const MenuRow& row) const
{
    return scaled(row.hasTickColumn ? Metrics::kMenuTickColumnWidth : Metrics::kMenuTextInset);
}

std::int32_t MenuLook::textStart(const MenuRow& row) const
{
    const auto swatch = row.hasSwatchColumn ? scaled(Metrics::kMenuSwatchSize) + scaled(Metrics::kGap) : 0;
    return leadingColumnWidth(row) + swatch;
}

std::int32_t MenuLook::shortcutWidth(const MenuRow& row) const
{
    return row.shortcut.isEmpty() ? 0 : scaled(Metrics::kMenuTextEndGap) + textWidth(font(), row.shortcut);
}

// Shortcuts sit at the row area's edge. The wider end gap leaves space for submenu arrows.
std::int32_t MenuLook::endGap(const MenuRow& row) const
{
    return scaled(row.shortcut.isEmpty() ? Metrics::kMenuTextEndGap : Metrics::kMenuTextInset);
}

std::int32_t MenuLook::rowWidth(const MenuRow& row) const
{
    return std::max(minRowWidth(), textStart(row) + textWidth(font(), row.text) + shortcutWidth(row) + endGap(row));
}

std::int32_t MenuLook::headingWidth(const juce::String& text) const
{
    const auto natural =
        scaled(Metrics::kMenuTextInset) + textWidth(font(FontWeight::Bold), text) + scaled(Metrics::kMenuTextEndGap);
    return std::max(minRowWidth(), natural);
}

void MenuLook::paintBody(juce::Graphics& g, const juce::Rectangle<std::int32_t> area) const
{
    g.setColour(palette_.surfaceBottom);
    g.fillRect(area);
    g.setColour(palette_.popupOutline);
    g.drawRect(area, juce::roundToInt(Metrics::kOutlineWidth));
}

void MenuLook::paintRow(juce::Graphics& g, const juce::Rectangle<std::int32_t> rowArea, const MenuRow& row) const
{
    if (row.highlighted)
    {
        g.setColour(palette_.controlHover);
        g.fillRoundedRectangle(rowArea.toFloat(), Metrics::kMenuRowCornerRadius);
    }
    const auto textColour = enabledColour(palette_.text, row.enabled);
    if (row.ticked && row.hasTickColumn)
    {
        g.setColour(textColour);
        fillIcon(g, checkIcon(), iconBox(rowArea.withWidth(leadingColumnWidth(row))));
    }
    if (row.swatch && row.hasSwatchColumn)
    {
        g.setColour(enabledColour(*row.swatch, row.enabled));
        fillSwatch(
            g, rowArea.withTrimmedLeft(leadingColumnWidth(row)).withWidth(scaled(Metrics::kMenuSwatchSize)).toFloat());
    }
    if (row.hasSubMenu)
    {
        const auto arrow = rowArea.withTrimmedRight(scaled(Metrics::kMenuSubmenuArrowInset))
                               .removeFromRight(scaled(Metrics::kMenuIconSize));
        g.setColour(enabledColour(row.highlighted ? palette_.text : palette_.secondaryText, row.enabled));
        fillIcon(g, submenuIcon(), iconBox(arrow));
    }
    g.setFont(font());
    auto textArea = rowArea.withTrimmedLeft(textStart(row)).withTrimmedRight(endGap(row));
    const auto shortcutArea = textArea.removeFromRight(shortcutWidth(row));
    if (row.shortcut.isNotEmpty())
    {
        g.setColour(enabledColour(palette_.secondaryText, row.enabled));
        g.drawText(row.shortcut, shortcutArea, juce::Justification::centredRight, false);
    }
    g.setColour(textColour);
    g.drawText(row.text, textArea, juce::Justification::centredLeft, true);
}

void MenuLook::paintHeading(juce::Graphics& g, const juce::Rectangle<std::int32_t> rowArea,
                            const juce::String& text) const
{
    g.setColour(palette_.secondaryText);
    g.setFont(font(FontWeight::Bold));
    g.drawText(text, rowArea.withTrimmedLeft(scaled(Metrics::kMenuTextInset)), juce::Justification::centredLeft, true);
}

void MenuLook::paintSeparator(juce::Graphics& g, const juce::Rectangle<std::int32_t> rowArea) const
{
    g.setColour(palette_.menuSeparator);
    g.fillRect(rowArea.withSizeKeepingCentre(rowArea.getWidth(), Metrics::kMenuSeparatorThickness));
}

void MenuLook::paintScrollStrip(juce::Graphics& g, const juce::Rectangle<std::int32_t> strip, const bool up) const
{
    const auto outline = juce::roundToInt(Metrics::kOutlineWidth);
    g.setColour(palette_.surfaceBottom);
    g.fillRect(strip.reduced(outline, 0));
    g.setColour(palette_.popupOutline);
    g.fillRect(up ? strip.withHeight(outline) : strip.withTop(strip.getBottom() - outline));
    g.setColour(palette_.secondaryText);
    fillIcon(g, up ? scrollUpIcon() : expandMoreIcon(), iconBox(strip));
}

} // namespace guitarcomposer::plugin
