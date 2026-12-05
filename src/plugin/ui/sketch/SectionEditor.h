// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"
#include "plugin/ui/components/HoverScrollViewport.h"
#include "plugin/ui/components/ValueMenu.h"
#include "plugin/ui/components/WordButton.h"
#include "plugin/ui/sketch/ChordRow.h"
#include "plugin/ui/sketch/MoodPicker.h"
#include "plugin/ui/sketch/PlaybackButtons.h"
#include "plugin/ui/sketch/RoleButton.h"
#include "plugin/ui/sketch/SectionDragButton.h"
#include "plugin/ui/sketch/SectionTabs.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

struct LabelCallbacks
{
    std::function<void(std::optional<sketch::SectionRole>)> roleChosen;
    MoodPicker::Callbacks mood;
};

class SectionEditor final : public juce::Component
{
  public:
    SectionEditor(SectionTabs::Callbacks tabs, ChordRow::Callbacks row, LabelCallbacks labels,
                  SectionDragButton::Callbacks drag, PlaybackButtons::Callbacks playback,
                  std::function<void(GridStep)> gridChosen, std::function<void(bool open)> ideasToggled);

    void setModel(SectionTabsModel tabs, ChordRowModel row);
    void showPlayback(bool playing, bool loop);
    void showPlayhead(std::optional<double> writtenBeats);
    void showIdeasOpen(bool open);
    void finishTyping();
    void selectAndShow(std::size_t slot);
    [[nodiscard]] std::int32_t preferredHeight() const;
    [[nodiscard]] std::int32_t spaceAboveTabs() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> panelArea() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    [[nodiscard]] std::int32_t toolbarHeight() const;
    [[nodiscard]] std::int32_t scrollBarThickness() const;

    SectionTabs tabs_;
    WordButton ideas_;
    juce::Label roleLabel_;
    RoleButton role_{roleEntries()};
    juce::Label moodLabel_;
    MoodPicker mood_;
    juce::Label gridLabel_;
    ValueMenu<GridStep> grid_;
    SectionDragButton drag_;
    PlaybackButtons playback_;
    juce::Label dragStatus_;
    ChordRow row_;
    HoverScrollViewport viewport_;
    std::optional<sketch::SectionId> shownSection_;
};

} // namespace guitarcomposer::plugin
