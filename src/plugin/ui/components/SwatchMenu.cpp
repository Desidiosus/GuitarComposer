// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SwatchMenu.h"

#include "BinaryData.h"
#include "plugin/ui/Theme.h"

#include <cstdint>
#include <memory>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kFirstItemId = 1;
constexpr std::int32_t kSwatchSize = 13;
constexpr std::int32_t kButtonSwatchSize = 9;
constexpr std::int32_t kTickColumnWidth = 22;
constexpr std::int32_t kTickSize = 16;
constexpr std::int32_t kItemHeight = 26;
constexpr std::int32_t kItemWidth = 150;
constexpr std::int32_t kChevronSize = 8;
constexpr float kSwatchCornerRadius = 2.0f;

const juce::Path& tickIcon()
{
    static const auto kIcon = iconPath(BinaryData::check_svg, BinaryData::check_svgSize);
    return kIcon;
}

const juce::Path& chevronIcon()
{
    static const auto kIcon = iconPath(BinaryData::expand_more_svg, BinaryData::expand_more_svgSize);
    return kIcon;
}

void fillSwatch(const juce::Graphics& g, const juce::Rectangle<float> area, const float size)
{
    g.fillRoundedRectangle(area.withSizeKeepingCentre(size, size), kSwatchCornerRadius);
}

class SwatchMenuItem final : public juce::PopupMenu::CustomComponent
{
  public:
    SwatchMenuItem(SwatchItem swatchItem, const bool ticked) : item_(std::move(swatchItem)), ticked_(ticked) {}

    void getIdealSize(std::int32_t& idealWidth, std::int32_t& idealHeight) override
    {
        idealWidth = widthForFont(*this, kItemWidth);
        idealHeight = widthForFont(*this, kItemHeight);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& palette = paletteOf(*this);
        auto area = getLocalBounds();
        if (isItemHighlighted())
        {
            g.setColour(palette.controlHover);
            g.fillRect(area);
        }
        g.setColour(palette.text);
        g.setFont(textFont(*this));
        const auto tick = area.removeFromLeft(widthForFont(*this, kTickColumnWidth)).toFloat();
        if (ticked_)
        {
            const auto tickSize = static_cast<float>(widthForFont(*this, kTickSize));
            fillIcon(g, tickIcon(), tick.withSizeKeepingCentre(tickSize, tickSize));
        }
        area.removeFromLeft(Metrics::kGap);
        const auto swatchSize = static_cast<float>(widthForFont(*this, kSwatchSize));
        const auto swatch = area.removeFromLeft(juce::roundToInt(swatchSize)).toFloat();
        if (item_.swatch)
        {
            g.setColour(item_.swatch(*this));
            fillSwatch(g, swatch, swatchSize);
        }
        area.removeFromLeft(Metrics::kGap);
        g.setColour(palette.text);
        g.drawText(item_.label, area, juce::Justification::centredLeft);
    }

  private:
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
    juce::PopupMenu menu;
    for (std::size_t index = 0; index < options_.size(); ++index)
    {
        menu.addCustomItem(kFirstItemId + static_cast<std::int32_t>(index),
                           std::make_unique<SwatchMenuItem>(options_[index], selected_ == index), nullptr,
                           options_[index].label);
        if (options_[index].separatorAfter)
        {
            menu.addSeparator();
        }
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&face_),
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
    g.setColour(palette.text);
    const auto chevronSize = static_cast<float>(widthForFont(*this, kChevronSize));
    fillIcon(g, chevronIcon(), area.removeFromRight(chevronSize * 2).withSizeKeepingCentre(chevronSize, chevronSize));
    if (menu_.selected_ >= menu_.options_.size())
    {
        return;
    }
    const auto& item = menu_.options_[menu_.selected_];
    if (item.swatch)
    {
        const auto swatchSize = static_cast<float>(widthForFont(*this, kButtonSwatchSize));
        g.setColour(item.swatch(*this));
        fillSwatch(g, area.removeFromLeft(swatchSize), swatchSize);
        area.removeFromLeft(static_cast<float>(Metrics::kGap));
    }
    g.setColour(item.swatch ? palette.text : palette.dimText);
    g.setFont(textFont(*this));
    g.drawText(item.label, area, juce::Justification::centredLeft, true);
}

} // namespace guitarcomposer::plugin
