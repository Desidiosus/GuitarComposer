// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

namespace guitarcomposer::plugin
{

class TopBar final : public juce::Component
{
  public:
    TopBar(std::function<void()> onSettings, std::function<void(std::int32_t)> onViewChosen);

    void addView(const juce::String& name, const juce::String& hintText);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    class GearButton final : public juce::Button
    {
      public:
        GearButton() : Button("Settings") {}

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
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

    GearButton settings_;
    ViewTabs tabs_;
};

} // namespace guitarcomposer::plugin
