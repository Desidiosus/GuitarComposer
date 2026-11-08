// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/GeneralSettingsPage.h"

#include "plugin/settings/WindowSizing.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

std::vector<ValueChoice<std::int32_t>::Entry> fontSizeEntries()
{
    std::vector<ValueChoice<std::int32_t>::Entry> entries;
    for (const std::int32_t percent : kFontPercents)
    {
        entries.push_back({.value = percent, .option = {juce::String(percent) + "%"}});
    }
    return entries;
}

} // namespace

GeneralSettingsPage::GeneralSettingsPage(SharedUserSettings& settings, WindowControls window)
    : settings_(settings), window_(std::move(window)), fontSize_(fontSizeEntries())
{
    windowSize_.onChoose = [this](const WindowSize size) { window_.chooseSize(size); };
    fontSize_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.window.fontPercent; });
    theme_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.window.theme; });
    statusBar_.onChange = settings_.setterFor([](UserSettings& stored) -> auto& { return stored.window.statusBar; });

    for (auto* row : {&windowSizeRow_, &fontSizeRow_, &themeRow_, &statusBarRow_})
    {
        addRow(*row);
    }
}

void GeneralSettingsPage::refresh()
{
    const auto window = settings_.windowSettings();
    refreshWindowSizes();
    refreshCurrentSize();
    fontSize_.setSelected(window.fontPercent);
    theme_.setSelected(window.theme);
    statusBar_.setOn(window.statusBar);
}

void GeneralSettingsPage::refreshCurrentSize()
{
    windowSize_.setCurrent(window_.currentSize());
}

void GeneralSettingsPage::refreshWindowSizes()
{
    const auto offered = offeredWindowSizes(window_.displaySize());
    if (const bool anyOffered = !offered.empty(); windowSizeRow_.isVisible() != anyOffered)
    {
        windowSizeRow_.setVisible(anyOffered);
        resized();
    }
    windowSize_.setOffered(offered);
}

} // namespace guitarcomposer::plugin
