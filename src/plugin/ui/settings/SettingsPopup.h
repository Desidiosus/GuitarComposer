// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/ModalPopup.h"
#include "plugin/ui/settings/GeneralSettingsPage.h"
#include "plugin/ui/settings/GuitarSettingsPage.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

class SettingsPopup final : public ModalPopup, SharedUserSettings::Listener
{
  public:
    SettingsPopup(SharedUserSettings& settings, WindowControls window);
    ~SettingsPopup() override;

    void open();
    void windowResized();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void userSettingsChanged() override;

  private:
    class PageTab final : public juce::Button
    {
      public:
        explicit PageTab(const juce::String& name);

        [[nodiscard]] std::int32_t preferredWidth() const;

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

    class PageTabs final : public juce::Component
    {
      public:
        void addTab(const juce::String& name, juce::Component& page);
        void resized() override;

      private:
        void setCurrentTabIndex(std::int32_t index) const;

        struct Tab
        {
            std::unique_ptr<PageTab> button;
            juce::Component* page = nullptr;
        };

        std::vector<Tab> tabs_;
    };

    class Dialog final : public Component
    {
      public:
        void setPageArea(juce::Rectangle<std::int32_t> area);
        void paint(juce::Graphics& g) override;

      private:
        juce::Rectangle<std::int32_t> page_;
    };

    void refresh();
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogArea() const override;

    SharedUserSettings& settings_;
    GeneralSettingsPage general_;
    GuitarSettingsPage guitar_;
    PageTabs tabs_;
    Dialog dialog_;
    juce::Label title_{"Settings", "Settings"};
    IconButton closeButton_;
};

} // namespace guitarcomposer::plugin
