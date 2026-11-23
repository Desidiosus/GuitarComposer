// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/lab/LabTab.h"
#include "plugin/ui/ClipDrag.h"

#include <memory>
#include <optional>

namespace guitarcomposer::plugin
{

class DragMidiSource final : public juce::Component
{
  public:
    DragMidiSource(std::function<std::optional<MidiClip>()> clipProvider, std::function<double()> bpmProvider);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent& event) override;

  private:
    void showDragEvent(ClipDragEvent dragEvent);
    void showStatus(const juce::String& text);

    std::function<std::optional<MidiClip>()> provider_;
    std::function<double()> bpm_;
    bool dragStarted_ = false;
    bool dragging_ = false;
    juce::String status_{"Drag to DAW"};
};

class ResultActions final : public juce::Component
{
  public:
    ResultActions(LabContext& labContext, std::function<std::optional<MidiClip>()> clipProvider);

    void resized() override;

  private:
    [[nodiscard]] double currentBpm() const;
    void exportMidi();
    void writeExport(const MidiClip& clip, const juce::File& chosen) const;

    LabContext& context_;
    std::function<std::optional<MidiClip>()> provider_;
    juce::TextButton auditionButton_{"Audition"};
    juce::TextButton stopButton_{"Stop"};
    DragMidiSource dragSource_;
    juce::TextButton exportButton_{"Export .mid..."};
    std::unique_ptr<juce::FileChooser> chooser_;
};

} // namespace guitarcomposer::plugin
