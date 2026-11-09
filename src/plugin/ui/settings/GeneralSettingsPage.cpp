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
    : SettingsPage(settings), window_(std::move(window)), fontSize_(fontSizeEntries()),
      windowSizeRow_(
          addRow("Window size", windowSize_, "Resizes the plugin window. You can also drag the window's edge."))
{
    windowSize_.onChoose = [this](const WindowSize size) { window_.chooseSize(size); };
    addRow("Font size", fontSize_, "Makes the text bigger or smaller.",
           [](auto& stored) -> auto& { return stored.window.fontPercent; });
    addRow("Theme", theme_, "Dark or light colours.", [](auto& stored) -> auto& { return stored.window.theme; });
    addRow("Status bar", statusBar_, "Shows a short hint here for whatever you point at.",
           [](auto& stored) -> auto& { return stored.window.statusBar; });
}

void GeneralSettingsPage::refresh()
{
    refreshWindowSizes();
    refreshCurrentSize();
    SettingsPage::refresh();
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
