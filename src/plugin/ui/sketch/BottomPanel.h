// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ValueChoice.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class BottomTab : std::uint8_t
{
    Scales,
    Voicings
};

class BottomPanel final : public juce::Component
{
  public:
    explicit BottomPanel(juce::Component& scales);

    void show(BottomTab tab);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    juce::Component& scales_;
    ValueChoice<BottomTab> switch_{{{.value = BottomTab::Scales, .option = juce::String("Scales")},
                                    {.value = BottomTab::Voicings, .option = juce::String("Voicings")}}};
};

} // namespace guitarcomposer::plugin
