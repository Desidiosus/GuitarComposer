// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Hint.h"

namespace guitarcomposer::plugin
{

namespace
{

const juce::Identifier kHintLabel{"hintLabel"};
const juce::Identifier kHintText{"hintText"};

} // namespace

void setHint(juce::Component& component, const Hint& hint)
{
    auto& properties = component.getProperties();
    properties.set(kHintLabel, hint.label);
    properties.set(kHintText, hint.text);
}

std::optional<Hint> hintFor(const juce::Component* component)
{
    for (; component != nullptr; component = component->getParentComponent())
    {
        if (const auto& properties = component->getProperties(); properties.contains(kHintLabel))
        {
            return Hint{.label = properties[kHintLabel].toString(), .text = properties[kHintText].toString()};
        }
    }
    return std::nullopt;
}

} // namespace guitarcomposer::plugin
