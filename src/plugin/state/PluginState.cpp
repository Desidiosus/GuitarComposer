// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "plugin/state/SketchState.h"
#include "plugin/state/StateValues.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

std::unique_ptr<juce::XmlElement> stateXml(const PluginState& state)
{
    const juce::ValueTree tree(ids::kState,
                               {{.name = ids::kFormatVersion, .value = kCurrentStateVersion},
                                {.name = ids::kPreviewSound, .value = state.previewSound}},
                               {instrumentTree(state.instrument), sketchTree(state.sketch)});
    return tree.createXml();
}

std::optional<PluginState> restoreState(const juce::XmlElement& xml, const guitar::TuningCatalogue& tunings,
                                        const theory::Catalogue& catalogue)
{
    if (!xml.hasTagName(ids::kState.toString()))
    {
        return std::nullopt;
    }

    if (const std::int32_t version = xml.getIntAttribute(ids::kFormatVersion.toString(), 0);
        version < 1 || version > kCurrentStateVersion)
    {
        return std::nullopt;
    }

    const auto saved = juce::ValueTree::fromXml(xml);
    PluginState state;
    state.instrument = restoreInstrument(saved.getChildWithName(ids::kInstrument), tunings);
    state.sketch = restoreSketch(saved.getChildWithName(ids::sketch::kSketch), catalogue);
    if (const auto& previewSound = saved.getProperty(ids::kPreviewSound); isBoolean(previewSound))
    {
        state.previewSound = previewSound;
    }
    return state;
}

} // namespace guitarcomposer::plugin
