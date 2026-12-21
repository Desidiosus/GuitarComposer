// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/HeaderMenuButton.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class WorkAreaPanel : std::uint8_t
{
    Scales,
    Record
};

void setUpPanelMenuButton(HeaderMenuButton& button, WorkAreaPanel current, std::function<void(WorkAreaPanel)> onChoose);

} // namespace guitarcomposer::plugin
