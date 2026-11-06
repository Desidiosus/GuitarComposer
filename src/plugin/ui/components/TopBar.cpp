// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TopBar.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kIconSize = 0.7f;
constexpr std::int32_t kHistoryButtonCount = 2;

juce::Path iconFrom(const char* data, const std::int32_t size)
{
    return juce::Drawable::createFromImageData(data, static_cast<std::size_t>(size))->getOutlineAsPath();
}

Hint historyHint(const juce::String& label, const juce::String& verb, const std::optional<std::string>& stepName)
{
    if (!stepName)
    {
        return {.label = label, .text = "Nothing to " + label.toLowerCase() + "."};
    }
    return {.label = label, .text = verb + ": " + juce::String(*stepName) + "."};
}

void placeIconButton(juce::Rectangle<std::int32_t>& area, juce::Component& button)
{
    button.setBounds(area.removeFromLeft(area.getHeight()).reduced(0, Metrics::kGap / 2));
    area.removeFromLeft(Metrics::kGap);
}

} // namespace

void TopBar::IconButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    const bool enabled = isEnabled();
    const auto face = enabled && isButtonDown  ? palette.selection
                      : enabled && isMouseOver ? palette.controlHover
                                               : palette.control;
    g.setColour(face);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius - 1);

    const float iconSize = std::min(area.getWidth(), area.getHeight()) * kIconSize;
    g.setColour(enabled ? palette.text : palette.dimText);
    g.fillPath(icon_, icon_.getTransformToScaleToFit(area.withSizeKeepingCentre(iconSize, iconSize), true));
}

void TopBar::ViewTabs::currentTabChanged(const std::int32_t index, const juce::String&)
{
    onChosen_(index);
}

TopBar::TopBar(std::function<void()> onSettings, std::function<void(std::int32_t)> onViewChosen,
               std::function<void()> onUndo, std::function<void()> onRedo)
    : settings_("Settings", iconFrom(BinaryData::settings_svg, BinaryData::settings_svgSize)),
      tabs_(std::move(onViewChosen)), undo_("Undo", iconFrom(BinaryData::undo_svg, BinaryData::undo_svgSize)),
      redo_("Redo", iconFrom(BinaryData::redo_svg, BinaryData::redo_svgSize))
{
    settings_.onClick = std::move(onSettings);
    undo_.onClick = std::move(onUndo);
    redo_.onClick = std::move(onRedo);
    setHint(settings_, {.label = "Settings", .text = "Window size, colours, chord names and your guitar."});
    showHistory({});
    addAndMakeVisible(settings_);
    addAndMakeVisible(tabs_);
    addAndMakeVisible(undo_);
    addAndMakeVisible(redo_);
}

void TopBar::showHistory(const sketch::StepNames& names)
{
    undo_.setEnabled(names.undo.has_value());
    redo_.setEnabled(names.redo.has_value());
    setHint(undo_, historyHint("Undo", "Take back", names.undo));
    setHint(redo_, historyHint("Redo", "Do again", names.redo));
}

std::int32_t TopBar::tabsRight() const
{
    const auto tabCount = tabs_.getNumTabs();
    if (tabCount == 0)
    {
        return tabs_.getX();
    }
    return std::min(tabs_.getX() + tabs_.getTabButton(tabCount - 1)->getRight(), tabs_.getRight());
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
    placeIconButton(area, settings_);
    const std::int32_t historyLength = kHistoryButtonCount * (area.getHeight() + Metrics::kGap);
    tabs_.setBounds(area.removeFromLeft(std::max(0, area.getWidth() - historyLength)));
    area.setLeft(tabsRight() + Metrics::kGap);
    placeIconButton(area, undo_);
    placeIconButton(area, redo_);
}

void TopBar::lookAndFeelChanged()
{
    tabs_.resized();
    resized();
}

} // namespace guitarcomposer::plugin
