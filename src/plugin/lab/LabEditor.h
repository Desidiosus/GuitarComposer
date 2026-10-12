// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/EngineWorker.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/InstrumentBar.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/PreferencesBar.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <optional>

namespace guitarcomposer::plugin
{

class LabEditor final : public juce::AudioProcessorEditor, juce::Timer, juce::ChangeListener
{
  public:
    explicit LabEditor(GuitarComposerProcessor& owner);
    ~LabEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

  private:
    struct PendingAudition
    {
        std::uint32_t processCallsAtRequest;
        juce::uint32 requestedAtMs;
    };

    void auditionRequested(const MidiClip& clip);
    void showHostNotice(bool visible);
    void refreshTabs() const;
    void leftHandedChanged(bool leftHanded);

    GuitarComposerProcessor& processor_;
    EngineWorker worker_;
    LabContext context_;

    juce::Label header_;
    juce::ToggleButton previewToggle_{"Preview sound"};
    juce::TextButton panicButton_{"Panic"};
    PreferencesBar preferences_;
    InstrumentBar instrumentBar_;
    juce::Label hostNotice_;
    juce::Label catalogueNotice_;
    juce::Label guitarNotice_;
    juce::TabbedComponent tabs_{juce::TabbedButtonBar::TabsAtTop};
    std::optional<PendingAudition> pendingAudition_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LabEditor)
};

} // namespace guitarcomposer::plugin
