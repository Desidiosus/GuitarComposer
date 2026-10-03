// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabTab.h"

#include "plugin/PluginProcessor.h"
#include "plugin/PluginState.h"

namespace guitarcomposer::plugin
{

void LabTab::refreshWhenVisible()
{
    stale_ = !isVisible();
    if (!stale_)
    {
        refresh();
    }
}

void LabTab::visibilityChanged()
{
    if (stale_ && isVisible())
    {
        stale_ = false;
        refresh();
    }
}

void LabTab::storeLab(std::initializer_list<std::pair<juce::Identifier, juce::var>> changes) const
{
    context_.processor.updateState(
        [&changes](const juce::ValueTree& state)
        {
            auto lab = state.getChildWithName(ids::kLab);
            for (const auto& [id, value] : changes)
            {
                lab.setProperty(id, value, nullptr);
            }
        });
}

juce::var LabTab::labProperty(const juce::Identifier& id) const
{
    juce::var value;
    context_.processor.readState([&](const juce::ValueTree& state)
                                 { value = state.getChildWithName(ids::kLab).getProperty(id); });
    return value;
}

} // namespace guitarcomposer::plugin
