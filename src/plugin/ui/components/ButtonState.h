// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct ButtonState
{
    bool enabled = true;
    bool highlighted = false;
    bool pressed = false;
    bool popupOpen = false;
    bool focused = false;
};

inline ButtonState buttonStateOf(const juce::Button& button, const bool isMouseOver, const bool isButtonDown)
{
    return {.enabled = button.isEnabled(),
            .highlighted = isMouseOver,
            .pressed = isButtonDown,
            .popupOpen = button.getToggleState(),
            .focused = button.hasKeyboardFocus(false)};
}

} // namespace guitarcomposer::plugin
