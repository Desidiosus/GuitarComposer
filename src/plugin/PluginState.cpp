// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

namespace guitarcomposer::plugin
{

juce::ValueTree makeDefaultState()
{
    juce::ValueTree state(ids::kState);
    state.setProperty(ids::kFormatVersion, kCurrentStateVersion, nullptr);
    state.setProperty(ids::kPreviewSound, true, nullptr);
    state.appendChild(juce::ValueTree(ids::kPreferences), nullptr);

    juce::ValueTree lab(ids::kLab);
    lab.setProperty(ids::kNotesInput, "C3 E3 G3", nullptr);
    state.appendChild(lab, nullptr);
    return state;
}

std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml)
{
    if (!xml.hasTagName(ids::kState.toString()))
    {
        return std::nullopt;
    }

    if (const int version = xml.getIntAttribute(ids::kFormatVersion.toString(), 0);
        version < 1 || version > kCurrentStateVersion)
    {
        return std::nullopt;
    }

    auto state = juce::ValueTree::fromXml(xml);
    if (!state.getChildWithName(ids::kPreferences).isValid())
    {
        state.appendChild(juce::ValueTree(ids::kPreferences), nullptr);
    }

    // Tabs use stored lab values as they are, so a missing value takes its default.
    auto lab = state.getOrCreateChildWithName(ids::kLab, nullptr);
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);
    for (int index = 0; index < defaults.getNumProperties(); ++index)
    {
        if (const auto id = defaults.getPropertyName(index); !lab.hasProperty(id))
        {
            lab.setProperty(id, defaults.getProperty(id), nullptr);
        }
    }
    return state;
}

} // namespace guitarcomposer::plugin
