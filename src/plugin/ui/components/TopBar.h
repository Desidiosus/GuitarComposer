// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/History.h"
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
        std::function<void()> settings;
        std::function<void(std::int32_t)> viewChosen;
        std::function<void()> undo;
        std::function<void()> redo;
        std::function<void(bool)> previewSoundChanged;
        std::function<void()> panic;
        std::function<void(bool)> followHostChanged;
        std::function<void(double)> tempoTyped;
        std::function<void(const analysis::TimeSignature&)> signatureTyped;
    };

    explicit TopBar(Callbacks callbacks);

    void addView(const juce::String& name, const juce::String& hintText);
    void showHistory(const sketch::StepNames& names);
    void showHistoryButtons(bool shown);
    void showPreviewSound(bool on);
    void showTransport(bool followHost, double bpm, const analysis::TimeSignature& signature);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    class ViewTabs final : public juce::TabbedButtonBar
    {
      public:
        explicit ViewTabs(std::function<void(std::int32_t)> onChosen)
            : TabbedButtonBar(TabsAtTop), onChosen_(std::move(onChosen))
        {
        }
        void currentTabChanged(std::int32_t index, const juce::String&) override;

      private:
        std::function<void(std::int32_t)> onChosen_;
    };

    void showMenu(const std::function<void()>& settings);
    [[nodiscard]] std::int32_t tabsRight() const;
    void showFollowHost(bool on);
    void placeText(juce::Rectangle<std::int32_t>& area, juce::Component& text, const juce::String& widestText,
                   std::int32_t gapAfter);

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
