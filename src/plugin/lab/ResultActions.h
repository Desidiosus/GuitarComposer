// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/lab/LabTab.h"

#include <optional>

namespace guitarcomposer::plugin
{

class ResultActions final : public juce::Component
{
  public:
    ResultActions(LabContext& labContext, std::function<std::optional<MidiClip>()> clipProvider);

    void resized() override;

  private:
    LabContext& context_;
    std::function<std::optional<MidiClip>()> provider_;
    juce::TextButton auditionButton_{"Audition"};
    juce::TextButton stopButton_{"Stop"};
};

} // namespace guitarcomposer::plugin
