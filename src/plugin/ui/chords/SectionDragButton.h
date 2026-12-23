// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/midi/MidiClip.h"
#include "plugin/ui/ClipDrag.h"
#include "plugin/ui/components/ErrorPopup.h"

#include <cstdint>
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
    [[nodiscard]] std::int32_t preferredWidth() const;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

  private:
    void timerCallback() override;
    void handleDragEvent(ClipDragEvent dragEvent);
    void showError(const juce::String& text);

    Callbacks callbacks_;
    juce::Path icon_;
    bool canDrag_ = false;
    bool dragStarted_ = false;
    bool pressed_ = false;
    bool dragging_ = false;
    ErrorPopup popup_;
};

} // namespace guitarcomposer::plugin
