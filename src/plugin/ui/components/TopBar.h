// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/History.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

namespace guitarcomposer::plugin
{

class TopBar final : public juce::Component
{
  public:
    TopBar(std::function<void()> onSettings, std::function<void(std::int32_t)> onViewChosen,
           std::function<void()> onUndo, std::function<void()> onRedo);

    void addView(const juce::String& name, const juce::String& hintText);
    void showHistory(const sketch::StepNames& names);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    class IconButton final : public juce::Button
    {
      public:
        IconButton(const juce::String& name, juce::Path icon) : Button(name), icon_(std::move(icon)) {}

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

      private:
        juce::Path icon_;
    };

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

    [[nodiscard]] std::int32_t tabsRight() const;

    IconButton settings_;
    ViewTabs tabs_;
    IconButton undo_;
    IconButton redo_;
};

} // namespace guitarcomposer::plugin
