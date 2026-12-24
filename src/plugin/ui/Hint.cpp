// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Hint.h"

namespace guitarcomposer::plugin
{

namespace
{

struct HintPropertyNames
{
    juce::Identifier label;
    juce::Identifier text;
};

const HintPropertyNames kHintPropertyNames{.label = "hintLabel", .text = "hintText"};
const HintPropertyNames kStatusMessagePropertyNames{.label = "statusMessageLabel", .text = "statusMessageText"};

void storeHint(juce::Component& component, const HintPropertyNames& names, const Hint& hint)
{
    auto& properties = component.getProperties();
    properties.set(names.label, hint.label);
    properties.set(names.text, hint.text);
}

std::optional<Hint> storedHint(const juce::Component& component, const HintPropertyNames& names)
{
    const auto& properties = component.getProperties();
    if (!properties.contains(names.label))
    {
        return std::nullopt;
    }
    return Hint{.label = properties[names.label].toString(), .text = properties[names.text].toString()};
}

} // namespace

void setHint(juce::Component& component, const Hint& hint)
{
    storeHint(component, kHintPropertyNames, hint);
}

std::optional<Hint> hintFor(const juce::Component* component)
{
    for (; component != nullptr; component = component->getParentComponent())
    {
        if (auto hint = storedHint(*component, kHintPropertyNames))
        {
            return hint;
        }
    }
    return std::nullopt;
}

void setStatusMessage(juce::Component& component, const Hint& message)
{
    storeHint(*component.getTopLevelComponent(), kStatusMessagePropertyNames, message);
}

void clearStatusMessage(juce::Component& component)
{
    auto& properties = component.getTopLevelComponent()->getProperties();
    properties.remove(kStatusMessagePropertyNames.label);
    properties.remove(kStatusMessagePropertyNames.text);
}

std::optional<Hint> statusMessageOf(const juce::Component& component)
{
    return storedHint(*component.getTopLevelComponent(), kStatusMessagePropertyNames);
}

} // namespace guitarcomposer::plugin
