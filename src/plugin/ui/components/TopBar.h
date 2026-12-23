// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/History.h"
#include "engine/theory/time/Meter.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/TypedField.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

namespace guitarcomposer::plugin
{

class TopBar final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void()> onNewSession;
        std::function<void()> onSettingsClick;
        std::function<void(std::int32_t)> onViewChange;
        std::function<void()> onUndo;
        std::function<void()> onRedo;
        std::function<void(bool)> onPreviewSoundChange;
        std::function<void()> onPanic;
        std::function<void(bool)> onFollowHostChange;
        std::function<void(double)> onTempoChange;
        std::function<void(const theory::TimeSignature&)> onSignatureChange;
    };

    explicit TopBar(Callbacks callbacks);

    void addView(const juce::String& name, const juce::String& hintText);
    void setStepNames(const session::StepNames& names);
    void setHistoryButtonsVisible(bool visible);
    void setPreviewSoundEnabled(bool on);
    void setTransport(bool followHost, double bpm, const theory::TimeSignature& signature);

    void resized() override;
    void lookAndFeelChanged() override;

  private:
    class ViewTabs final : public juce::TabbedButtonBar
    {
      public:
        explicit ViewTabs(std::function<void(std::int32_t)> onChange)
            : TabbedButtonBar(TabsAtTop), onChange_(std::move(onChange))
        {
        }
        void currentTabChanged(std::int32_t index, const juce::String&) override;

      private:
        std::function<void(std::int32_t)> onChange_;
    };

    [[nodiscard]] std::int32_t tabsRight() const;
    void setFollowHost(bool on);

    IconButton menu_;
    ViewTabs tabs_;
    IconButton undo_;
    IconButton redo_;
    juce::Path soundOnIcon_;
    juce::Path soundOffIcon_;
    IconButton previewSound_;
    bool previewSoundOn_ = true;
    IconButton panic_;
    juce::Path followOnIcon_;
    juce::Path followOffIcon_;
    IconButton followHost_;
    bool followHostOn_ = true;
    TypedField tempo_;
    juce::Label tempoUnit_;
    TypedField signature_;
};

} // namespace guitarcomposer::plugin
