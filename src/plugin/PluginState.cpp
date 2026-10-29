// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

#include "plugin/InstrumentState.h"
#include "plugin/StateValues.h"

namespace guitarcomposer::plugin
{

juce::ValueTree makeDefaultState()
{
    juce::ValueTree state(ids::kState);
    state.setProperty(ids::kFormatVersion, kCurrentStateVersion, nullptr);
    state.setProperty(ids::kPreviewSound, true, nullptr);
    state.appendChild(makeDefaultInstrument(), nullptr);
    return state;
}

std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml,
                                            const guitar::TuningCatalogue& tunings)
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

    const auto saved = juce::ValueTree::fromXml(xml);
    auto state = makeDefaultState();
    if (const auto& previewSound = saved.getProperty(ids::kPreviewSound); isBoolean(previewSound))
    {
        state.setProperty(ids::kPreviewSound, static_cast<bool>(previewSound), nullptr);
    }

    state.getChildWithName(ids::kInstrument)
        .copyPropertiesFrom(restoreInstrument(saved.getChildWithName(ids::kInstrument), tunings), nullptr);
    return state;
}

} // namespace guitarcomposer::plugin
