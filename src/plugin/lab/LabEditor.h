// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/EngineWorker.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/LabInstrumentBar.h"
#include "plugin/lab/LabSettingsBar.h"
#include "plugin/lab/LabTab.h"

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

    struct AnalysisSettings
    {
        theory::DisplayOptions display;
        guitar::Setup setup;

        bool operator==(const AnalysisSettings&) const = default;
    };

    void auditionRequested(const MidiClip& clip);
    void showHostNotice(bool visible);
    [[nodiscard]] AnalysisSettings currentAnalysisSettings() const;
    void refreshTabsIfChanged(AnalysisSettings latest);
    void refreshTabs() const;

    GuitarComposerProcessor& processor_;
    EngineWorker worker_;
    LabContext context_;

    juce::Label header_;
    juce::ToggleButton previewToggle_{"Preview sound"};
    juce::TextButton panicButton_{"Panic"};
    LabSettingsBar labSettingsBar_;
    LabInstrumentBar labInstrumentBar_;
    juce::Label hostNotice_;
    juce::TabbedComponent tabs_{juce::TabbedButtonBar::TabsAtTop};
    std::optional<PendingAudition> pendingAudition_;
    AnalysisSettings analysisSettings_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LabEditor)
};

} // namespace guitarcomposer::plugin
