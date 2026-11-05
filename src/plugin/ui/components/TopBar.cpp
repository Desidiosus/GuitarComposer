// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TopBar.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kIconSize = 0.7f;

const juce::Path& settingsIcon()
{
    static const auto kIcon =
        juce::Drawable::createFromImageData(BinaryData::settings_svg, BinaryData::settings_svgSize)->getOutlineAsPath();
    return kIcon;
}

} // namespace

void TopBar::GearButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    const auto face = isButtonDown ? palette.selection : (isMouseOver ? palette.controlHover : palette.control);
    g.setColour(face);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius - 1);

    const float iconSize = std::min(area.getWidth(), area.getHeight()) * kIconSize;
    const auto& icon = settingsIcon();
    g.setColour(palette.text);
    g.fillPath(icon, icon.getTransformToScaleToFit(area.withSizeKeepingCentre(iconSize, iconSize), true));
}

void TopBar::ViewTabs::currentTabChanged(const std::int32_t index, const juce::String&)
{
    onChosen_(index);
}

TopBar::TopBar(std::function<void()> onSettings, std::function<void(std::int32_t)> onViewChosen)
    : tabs_(std::move(onViewChosen))
{
    settings_.onClick = std::move(onSettings);
    setHint(settings_, {.label = "Settings", .text = "Window size, colours, chord names and your guitar."});
    addAndMakeVisible(settings_);
    addAndMakeVisible(tabs_);
}

void TopBar::addView(const juce::String& name, const juce::String& hintText)
{
    tabs_.addTab(name, juce::Colours::transparentBlack, -1);
    setHint(*tabs_.getTabButton(tabs_.getNumTabs() - 1), {.label = name, .text = hintText});
}

void TopBar::paint(juce::Graphics& g)
{
    g.setColour(paletteOf(*this).raised);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), Metrics::kCornerRadius);
}

void TopBar::resized()
{
    auto area = getLocalBounds().reduced(Metrics::kGap, Metrics::kGap / 2);
    settings_.setBounds(area.removeFromLeft(area.getHeight()).reduced(0, Metrics::kGap / 2));
    area.removeFromLeft(Metrics::kGap);
    tabs_.setBounds(area);
}

} // namespace guitarcomposer::plugin
