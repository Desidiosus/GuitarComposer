// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/ModalPopup.h"
#include "plugin/ui/settings/GeneralSettingsPage.h"
#include "plugin/ui/settings/GuitarSettingsPage.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SettingsPopup final : public ModalPopup, SharedUserSettings::Listener
{
  public:
    SettingsPopup(SharedUserSettings& settings, WindowControls window);
    ~SettingsPopup() override;

    void open();
    void windowResized();

    void resized() override;
    void lookAndFeelChanged() override;
    void userSettingsChanged() override;

  private:
    class PageTabs final : public juce::TabbedComponent
    {
      public:
        PageTabs() : TabbedComponent(juce::TabbedButtonBar::TabsAtTop) {}
        void currentTabChanged(std::int32_t, const juce::String&) override;

      protected:
        juce::TabBarButton* createTabButton(const juce::String& name, std::int32_t) override;
    };

    class Dialog final : public Component
    {
      public:
        explicit Dialog(const PageTabs& pageTabs) : tabs_(pageTabs) {}
        void paint(juce::Graphics& g) override;

      private:
        const PageTabs& tabs_;
    };

    void refresh();
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogArea() const override;

    SharedUserSettings& settings_;
    GeneralSettingsPage general_;
    GuitarSettingsPage guitar_;
    PageTabs tabs_;
    Dialog dialog_{tabs_};
    juce::Label title_{"Settings", "Settings"};
    IconButton closeButton_;
};

} // namespace guitarcomposer::plugin
