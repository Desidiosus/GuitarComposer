// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/WorkAreaPanel.h"

#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <array>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

struct PanelEntry
{
    WorkAreaPanel panel;
    const char* label;
};

constexpr std::array kPanels{PanelEntry{.panel = WorkAreaPanel::Scales, .label = "Scales"},
                             PanelEntry{.panel = WorkAreaPanel::Record, .label = "Record"}};

constexpr auto kPanelMenuHint = "Switch between the scales and what you recorded.";

std::int32_t menuIdOf(const WorkAreaPanel panel)
{
    return static_cast<std::int32_t>(panel) + 1;
}

const char* labelOf(const WorkAreaPanel panel)
{
    return kPanels[static_cast<std::size_t>(panel)].label;
}

void showPanelMenu(HeaderMenuButton& button, const WorkAreaPanel current, std::function<void(WorkAreaPanel)> onChoose)
{
    auto menu = themedMenu(button);
    for (const auto& [panel, label] : kPanels)
    {
        menu.addItem(menuIdOf(panel), label, true, panel == current);
    }
    showButtonMenu(button, std::move(menu),
                   [onChoose = std::move(onChoose)](const std::int32_t id)
                   {
                       if (id != 0 && onChoose)
                       {
                           onChoose(static_cast<WorkAreaPanel>(id - 1));
                       }
                   });
}

} // namespace

void setUpPanelMenuButton(HeaderMenuButton& button, const WorkAreaPanel current,
                          std::function<void(WorkAreaPanel)> onChoose)
{
    button.setButtonText(labelOf(current));
    setHint(button, {.label = labelOf(current), .text = kPanelMenuHint});
    button.onClick = [&button, current, onChoose = std::move(onChoose)] { showPanelMenu(button, current, onChoose); };
}

} // namespace guitarcomposer::plugin
