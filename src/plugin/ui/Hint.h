// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

struct Hint
{
    juce::String label;
    juce::String text;

    bool operator==(const Hint&) const = default;
};

void setHint(juce::Component& component, const Hint& hint);

std::optional<Hint> hintFor(const juce::Component* component);

/// The status bar displays \p message until the mouse moves onto something with another hint.
void setStatusMessage(juce::Component& component, const Hint& message);

void clearStatusMessage(juce::Component& component);

std::optional<Hint> statusMessageOf(const juce::Component& component);

} // namespace guitarcomposer::plugin
