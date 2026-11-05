// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/settings/ChordNameSettingsPage.h"
#include "plugin/ui/settings/GeneralSettingsPage.h"
#include "plugin/ui/settings/GuitarSettingsPage.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SettingsPopup final : public juce::Component, SharedUserSettings::Listener
{
  public:
    SettingsPopup(SharedUserSettings& settings, WindowControls window);
    ~SettingsPopup() override;

    void open();
    void windowResized();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseDown(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void userSettingsChanged() override;

  private:
    class CloseButton final : public juce::Button
    {
      public:
        CloseButton() : Button("Close") {}

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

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

    void close();
    void refresh();
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogBounds() const;

    SharedUserSettings& settings_;
    GeneralSettingsPage general_;
    ChordNameSettingsPage chordNames_;
    GuitarSettingsPage guitar_;
    PageTabs tabs_;
    Dialog dialog_{tabs_};
    juce::Label title_{"Settings", "Settings"};
    CloseButton closeButton_;
};

} // namespace guitarcomposer::plugin
