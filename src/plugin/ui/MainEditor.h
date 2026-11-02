// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/PluginProcessor.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/StatusBar.h"
#include "plugin/ui/components/TopBar.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <optional>
#include <vector>

#if GUITARCOMPOSER_LAB
#include "plugin/lab/LabView.h"
#endif

namespace guitarcomposer::plugin
{

class MainEditor final : public juce::AudioProcessorEditor, SharedUserSettings::Listener, juce::Timer
{
  public:
    explicit MainEditor(GuitarComposerProcessor& owner);
    ~MainEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    [[nodiscard]] WindowSize screenSize() const;
    void userSettingsChanged() override;
    void timerCallback() override;

  private:
    void addView(Component& view, const juce::String& name, const juce::String& hintText);
    void showView(int index);
    void applyResizeLimits(int percent);
    void rescaleWindow(int fromPercent, int toPercent);
    void layoutContent();
    void trackSize();
    void finishOpening();
    void resizeForSettings(WindowSize size);
    void rememberSize(const std::optional<WindowSize>& size) const;

    GuitarComposerProcessor& processor_;
    SharedUserSettings::OpenEditor openEditor_{processor_.userSettings()};
    ThemedLookAndFeel lookAndFeel_;
    WindowSettings applied_;
    WindowSizeTracker sizeTracker_{kMinimumWindowSize};
    bool resizingForSettings_ = false;
    WindowSize openingSize_;
    bool shown_ = false;
    Component content_;
    TopBar topBar_{{}, [this](const int index) { showView(index); }};
    Component sketchView_;
    Component chordLibraryView_;
#if GUITARCOMPOSER_LAB
    LabView labView_{processor_};
#endif
    std::vector<Component*> views_;
    StatusBar statusBar_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainEditor)
};

} // namespace guitarcomposer::plugin
