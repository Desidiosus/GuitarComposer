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
    : SettingsPage(settings), window_(std::move(window)),
      windowSize_([this](const WindowSize size) { window_.onSizeChange(size); }), fontSize_(fontSizeEntries())
{
    addGroup("Window");
    windowSizeRow_ =
        &addRow("Window size", windowSize_, "Resizes the plugin window. You can also drag the window's edge.");
    addRow("Font size", fontSize_, "Makes the text bigger or smaller.",
           [](auto& stored) -> auto& { return stored.window.fontPercent; });
    addRow("Theme", theme_, "Dark or light colours.", [](auto& stored) -> auto& { return stored.window.theme; });
    addRow("Status bar", statusBar_, "Displays a short hint here for whatever you point at.",
           [](auto& stored) -> auto& { return stored.window.statusBar; });
    addGroup("Chord names");
    addRow("Symbol style", symbolStyle_, "How chord names are written.",
           [](auto& stored) -> auto& { return stored.chordNames.symbolStyle; });
    addRow("Secondary numerals (V7/V)", secondaryNumerals_,
           Hint{.label = "Secondary numerals", .text = "Write chords like D7 in C major as V7/V."},
           [](auto& stored) -> auto& { return stored.chordNames.secondaryNumerals; });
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
    const auto offered = offeredWindowSizes(window_.minimumSize(), window_.displaySize());
    if (const bool anyOffered = !offered.empty(); windowSizeRow_->isVisible() != anyOffered)
    {
        windowSizeRow_->setVisible(anyOffered);
        resized();
    }
    windowSize_.setOffered(offered);
}

} // namespace guitarcomposer::plugin
