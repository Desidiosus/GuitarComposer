// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Hint.h"

namespace guitarcomposer::plugin
{

namespace
{

const juce::Identifier kHintLabel{"hintLabel"};
const juce::Identifier kHintText{"hintText"};
const juce::Identifier kStatusMessageLabel{"statusMessageLabel"};
const juce::Identifier kStatusMessageText{"statusMessageText"};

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

void setStatusMessage(juce::Component& component, const Hint& message)
{
    auto& properties = component.getTopLevelComponent()->getProperties();
    properties.set(kStatusMessageLabel, message.label);
    properties.set(kStatusMessageText, message.text);
}

void clearStatusMessage(juce::Component& component)
{
    auto& properties = component.getTopLevelComponent()->getProperties();
    properties.remove(kStatusMessageLabel);
    properties.remove(kStatusMessageText);
}

std::optional<Hint> statusMessageOf(const juce::Component& component)
{
    const auto& properties = component.getTopLevelComponent()->getProperties();
    if (!properties.contains(kStatusMessageLabel))
    {
        return std::nullopt;
    }
    return Hint{.label = properties[kStatusMessageLabel].toString(), .text = properties[kStatusMessageText].toString()};
}

} // namespace guitarcomposer::plugin
