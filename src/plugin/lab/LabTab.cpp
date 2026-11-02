// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabTab.h"

#include "plugin/PluginProcessor.h"

namespace guitarcomposer::plugin
{

void LabTab::refreshWhenVisible()
{
    stale_ = !isShowing();
    if (!stale_)
    {
        refresh();
    }
}

void LabTab::visibilityChanged()
{
    if (stale_ && isShowing())
    {
        stale_ = false;
        refresh();
    }
}

guitar::Setup labGuitarSetup(const GuitarComposerProcessor& processor)
{
    auto setup = processor.guitarSetup();
    processor.readLabSettings(
        [&profile = setup.profile](const juce::ValueTree& lab)
        {
            profile.maxSpan = lab.getProperty(ids::kShapeMaxSpan);
            profile.maxFingers = lab.getProperty(ids::kShapeMaxFingers);
        });
    setup.profile = setup.profile.clamped();
    return setup;
}

void storeLab(const LabContext& context,
              std::initializer_list<std::pair<juce::Identifier, juce::var>> changes)
{
    context.processor.updateLabSettings(
        [&changes](juce::ValueTree& lab)
        {
            for (const auto& [id, value] : changes)
            {
                lab.setProperty(id, value, nullptr);
            }
        });
}

void LabTab::storeLab(const std::initializer_list<std::pair<juce::Identifier, juce::var>> changes) const
{
    plugin::storeLab(context_, changes);
}

juce::var LabTab::labProperty(const juce::Identifier& id) const
{
    juce::var value;
    context_.processor.readLabSettings([&](const juce::ValueTree& lab) { value = lab.getProperty(id); });
    return value;
}

} // namespace guitarcomposer::plugin
