// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/midi/MidiClip.h"
#include "plugin/ui/ClipDrag.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SectionDragButton final : public juce::Component, juce::Timer
{
  public:
    struct Callbacks
    {
        std::function<MidiClip()> clip;
        std::function<double()> bpm;
    };

    explicit SectionDragButton(Callbacks callbacks);

    void setCanDrag(bool canDrag);

    std::function<void(const juce::String&)> onStatus;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

  private:
    void timerCallback() override;
    void showDragEvent(ClipDragEvent dragEvent);
    void showStatus(const juce::String& text);

    Callbacks callbacks_;
    juce::Path icon_;
    bool canDrag_ = false;
    bool dragStarted_ = false;
    bool dragging_ = false;
};

} // namespace guitarcomposer::plugin
