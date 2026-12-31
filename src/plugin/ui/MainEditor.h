// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/PluginProcessor.h"
#include "plugin/ui/ChordsView.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ConfirmPopup.h"
#include "plugin/ui/components/StatusBar.h"
#include "plugin/ui/components/TopBar.h"
#include "plugin/ui/library/ChordLibraryView.h"
#include "plugin/ui/settings/SettingsPopup.h"

#include <cstdint>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <optional>
#include <vector>

#if GUITARCOMPOSER_LAB
#include "plugin/lab/LabView.h"
#endif

namespace guitarcomposer::plugin
{

class MainEditor final : public juce::AudioProcessorEditor,
                         SharedUserSettings::Listener,
                         juce::ChangeListener,
                         juce::Timer
{
  public:
    explicit MainEditor(GuitarComposerProcessor& owner);
    ~MainEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void userSettingsChanged() override;
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    bool keyPressed(const juce::KeyPress& key) override;

  private:
    struct View
    {
        Component* component;
        SafePointer<Component> focus;
    };

    [[nodiscard]] WindowControls windowControls();
    void chooseWindowSize(WindowSize size);
    [[nodiscard]] WindowSize currentSize() const;
    [[nodiscard]] WindowSize displayAreaSize(juce::Rectangle<float> juce::Displays::Display::* area) const;
    [[nodiscard]] WindowSize screenSize() const;
    [[nodiscard]] WindowSize displaySize() const;
    [[nodiscard]] WindowSize minimumSize() const;
    [[nodiscard]] WindowSize fittedSize(WindowSize wanted) const;
    void askToStartNewSession();
    void refreshTopBar();
    void refreshHistory();
    void refreshTransport();
    void changePlaybackSettings(const std::function<void(PlaybackSettings&)>& change);
    void addView(Component& view, const juce::String& name, const juce::String& hintText);
    void setCurrentView(std::int32_t index);
    void layoutContent();
    void trackSize();
    void finishOpening();
    void applyMinimumSize();
    void updateNativeLimits() const;
    void resizeForSettings(WindowSize size);
    void rememberSize(const std::optional<WindowSize>& size) const;

    GuitarComposerProcessor& processor_;
    SharedUserSettings::OpenEditor openEditor_{processor_.userSettings()};
    ThemedLookAndFeel lookAndFeel_;
    WindowSettings applied_;
    WindowSizeTracker sizeTracker_{kDefaultWindowSize};
    bool resizingForSettings_ = false;
    WindowSize openingSize_;
    bool opened_ = false;
    TopBar topBar_{{.onNewSession = [this] { askToStartNewSession(); },
                    .onSettingsClick = [this] { settingsPopup_.open(); },
                    .onViewChange = [this](const std::int32_t index) { setCurrentView(index); },
                    .onUndo = [this] { chordsView_.undo(); },
                    .onRedo = [this] { chordsView_.redo(); },
                    .onPreviewSoundChange = [this](const bool on)
                    { changePlaybackSettings([on](PlaybackSettings& settings) { settings.previewSound = on; }); },
                    .onPanic = [this] { processor_.playback().panic(); },
                    .onFollowHostChange = [this](const bool follow)
                    { changePlaybackSettings([follow](PlaybackSettings& settings) { settings.followHost = follow; }); },
                    .onTempoChange = [this](const double bpm)
                    { changePlaybackSettings([bpm](PlaybackSettings& settings) { settings.internalBpm = bpm; }); },
                    .onSignatureChange =
                        [this](const theory::TimeSignature& signature)
                    {
                        changePlaybackSettings([&signature](PlaybackSettings& settings)
                                               { settings.internalSignature = signature; });
                    }}};
    ChordsView chordsView_{processor_};
    ChordLibraryView chordLibraryView_{processor_};
#if GUITARCOMPOSER_LAB
    LabView labView_{processor_};
#endif
    std::vector<View> views_;
    SettingsPopup settingsPopup_{processor_.userSettings(), windowControls()};
    ConfirmPopup confirm_;
    StatusBar statusBar_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainEditor)
};

} // namespace guitarcomposer::plugin
