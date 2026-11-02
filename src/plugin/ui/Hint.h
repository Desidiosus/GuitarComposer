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

} // namespace guitarcomposer::plugin
