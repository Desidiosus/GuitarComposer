// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ResultActions.h"

#include "plugin/PluginProcessor.h"

namespace guitarcomposer::plugin
{

ResultActions::ResultActions(LabContext& labContext, std::function<std::optional<MidiClip>()> clipProvider)
    : context_(labContext), provider_(std::move(clipProvider))
{
    auditionButton_.onClick = [this]
    {
        if (const auto clip = provider_())
        {
            context_.audition(*clip);
        }
    };
    stopButton_.onClick = [this] { context_.processor.stopAudition(); };

    addAndMakeVisible(auditionButton_);
    addAndMakeVisible(stopButton_);
}

void ResultActions::resized()
{
    auto area = getLocalBounds();
    auditionButton_.setBounds(area.removeFromLeft(100));
    area.removeFromLeft(8);
    stopButton_.setBounds(area.removeFromLeft(70));
}

} // namespace guitarcomposer::plugin
