// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/PluginProcessor.h"
#include "plugin/ui/fretboard/FretboardView.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SketchView final : public juce::Component, juce::ChangeListener
{
  public:
    explicit SketchView(GuitarComposerProcessor& processor);
    ~SketchView() override;

    void resized() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

  private:
    void refresh();

    GuitarComposerProcessor& processor_;
    FretboardView fretboard_;
};

} // namespace guitarcomposer::plugin
