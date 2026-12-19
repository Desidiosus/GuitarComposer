// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/LookAndFeel.h"
#include "plugin/ui/Palette.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

struct MenuRow
{
    juce::String text;
    juce::String shortcut = {};
    bool hasTickColumn = false;
    bool ticked = false;
    bool enabled = true;
    bool highlighted = false;
    bool hasSubMenu = false;
    bool hasSwatchColumn = false;
    std::optional<juce::Colour> swatch = std::nullopt;
};

/// Rows are painted into their tile, the part of the row inside the menu's inset.
class MenuLook
{
  public:
    MenuLook(const Palette& palette, float fontScale);

    [[nodiscard]] std::int32_t rowHeight() const;
    [[nodiscard]] std::int32_t rowWidth(const MenuRow& row) const;
    [[nodiscard]] std::int32_t headingWidth(const juce::String& text) const;
    [[nodiscard]] static std::int32_t separatorHeight();

    void paintBody(juce::Graphics& g, juce::Rectangle<std::int32_t> area) const;
    void paintRow(juce::Graphics& g, juce::Rectangle<std::int32_t> tile, const MenuRow& row) const;
    void paintHeading(juce::Graphics& g, juce::Rectangle<std::int32_t> tile, const juce::String& text) const;
    void paintSeparator(juce::Graphics& g, juce::Rectangle<std::int32_t> tile) const;
    void paintScrollStrip(juce::Graphics& g, juce::Rectangle<std::int32_t> strip, bool up) const;

  private:
    [[nodiscard]] std::int32_t scaled(std::int32_t pixels) const;
    [[nodiscard]] std::int32_t minTileWidth() const;
    [[nodiscard]] std::int32_t leadWidth(const MenuRow& row) const;
    [[nodiscard]] std::int32_t textStart(const MenuRow& row) const;
    [[nodiscard]] std::int32_t shortcutRoom(const MenuRow& row) const;
    [[nodiscard]] std::int32_t endGap(const MenuRow& row) const;
    [[nodiscard]] juce::Font font(FontWeight weight = FontWeight::Regular) const;
    [[nodiscard]] juce::Rectangle<float> iconBox(juce::Rectangle<std::int32_t> area) const;

    const Palette& palette_;
    float fontScale_;
};

} // namespace guitarcomposer::plugin
