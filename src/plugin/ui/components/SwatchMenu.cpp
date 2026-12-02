// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SwatchMenu.h"

#include "BinaryData.h"
#include "plugin/ui/MenuLook.h"
#include "plugin/ui/Theme.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kFirstItemId = 1;
constexpr std::int32_t kButtonSwatchSize = 9;
constexpr std::int32_t kChevronSize = 16;

std::int32_t itemIdOf(const std::size_t index)
{
    return kFirstItemId + static_cast<std::int32_t>(index);
}

const juce::Path& chevronIcon()
{
    static const auto kIcon = iconPath(BinaryData::expand_more_svg, BinaryData::expand_more_svgSize);
    return kIcon;
}

class SwatchMenuItem final : public juce::PopupMenu::CustomComponent
{
  public:
    SwatchMenuItem(SwatchItem swatchItem, const bool ticked) : item_(std::move(swatchItem)), ticked_(ticked) {}

    void getIdealSize(std::int32_t& idealWidth, std::int32_t& idealHeight) override
    {
        const auto look = menuLookOf(*this);
        idealWidth = look.rowWidth(row());
        idealHeight = look.rowHeight();
    }

    void paint(juce::Graphics& g) override { menuLookOf(*this).paintRow(g, getLocalBounds(), row()); }

  private:
    [[nodiscard]] MenuRow row() const
    {
        return {.text = item_.label,
                .hasTickColumn = true,
                .ticked = ticked_,
                .highlighted = isItemHighlighted(),
                .hasSwatchColumn = true,
                .swatch = item_.swatch ? std::optional(item_.swatch(*this)) : std::nullopt};
    }

    SwatchItem item_;
    bool ticked_;
};

} // namespace

SwatchMenu::SwatchMenu(std::vector<Option> options) : options_(std::move(options))
{
    face_.onClick = [this] { openMenu(); };
    addAndMakeVisible(face_);
}

juce::Point<std::int32_t> SwatchMenu::preferredSize() const
{
    return {widthForFont(*this, Metrics::kWideMenuWidth), Metrics::kControlHeight};
}

void SwatchMenu::resized()
{
    face_.setBounds(getLocalBounds());
}

void SwatchMenu::setSelectedIndex(const std::int32_t index)
{
    selected_ = static_cast<std::size_t>(index);
    face_.repaint();
}

void SwatchMenu::choose(const std::size_t index)
{
    if (index == selected_)
    {
        return;
    }
    selected_ = index;
    face_.repaint();
    selectionChanged(static_cast<std::int32_t>(index));
}

void SwatchMenu::openMenu()
{
    auto menu = themedMenu(*this);
    for (std::size_t index = 0; index < options_.size(); ++index)
    {
        menu.addCustomItem(itemIdOf(index), std::make_unique<SwatchMenuItem>(options_[index], selected_ == index),
                           nullptr, options_[index].label);
        if (options_[index].separatorAfter)
        {
            menu.addSeparator();
        }
    }
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(&face_).withInitiallySelectedItem(itemIdOf(selected_)),
        [safe = SafePointer(this)](const std::int32_t chosen)
        {
            if (safe != nullptr && chosen >= kFirstItemId)
            {
                safe->choose(static_cast<std::size_t>(chosen - kFirstItemId));
            }
        });
}

SwatchMenu::Face::Face(SwatchMenu& menu) : Button({}), menu_(menu) {}

void SwatchMenu::Face::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    auto area = getLocalBounds().toFloat();
    fillControl(g, *this, area, isMouseOver);
    area.reduce(static_cast<float>(Metrics::kGap), 0.0f);
    g.setColour(palette.bone);
    const auto chevronSize = static_cast<float>(widthForFont(*this, kChevronSize));
    fillIcon(g, chevronIcon(), area.removeFromRight(chevronSize));
    if (menu_.selected_ >= menu_.options_.size())
    {
        return;
    }
    const auto& item = menu_.options_[menu_.selected_];
    if (item.swatch)
    {
        const auto swatchSize = static_cast<float>(widthForFont(*this, kButtonSwatchSize));
        g.setColour(item.swatch(*this));
        fillSwatch(g, area.removeFromLeft(swatchSize));
        area.removeFromLeft(static_cast<float>(Metrics::kGap));
    }
    g.setColour(item.swatch ? palette.bone : palette.parchment);
    g.setFont(textFont(*this));
    g.drawText(item.label, area, juce::Justification::centredLeft, true);
}

} // namespace guitarcomposer::plugin
