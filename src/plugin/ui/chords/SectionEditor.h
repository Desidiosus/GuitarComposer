// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"
#include "plugin/ui/chords/ChordRow.h"
#include "plugin/ui/chords/MoodPicker.h"
#include "plugin/ui/chords/PlaybackButtons.h"
#include "plugin/ui/chords/RoleButton.h"
#include "plugin/ui/chords/SectionDragButton.h"
#include "plugin/ui/chords/SectionTabs.h"
#include "plugin/ui/components/HoverScrollViewport.h"
#include "plugin/ui/components/ValueMenu.h"
#include "plugin/ui/components/WordButton.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct RoleAndMoodCallbacks
{
    std::function<void(std::optional<session::SectionRole>)> roleChosen;
    MoodPicker::Callbacks mood;
};

class SectionEditor final : public juce::Component
{
  public:
    SectionEditor(SectionTabs::Callbacks tabs, ChordRow::Callbacks row, RoleAndMoodCallbacks labels,
                  SectionDragButton::Callbacks drag, PlaybackButtons::Callbacks playback,
                  std::function<void(GridStep)> gridChosen, std::function<void(bool open)> ideasToggled,
                  std::function<void(std::vector<std::size_t> selected)> repeatPressed);

    void setModel(SectionTabsModel tabs, ChordRowModel row);
    void showPlayback(bool playing, bool loop);
    void showPlayhead(std::optional<double> writtenBeats);
    void showIdeasOpen(bool open);
    void finishTyping();
    bool openRepeatCount();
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
    [[nodiscard]] ChordRow::Callbacks withEditorCallbacks(ChordRow::Callbacks row);
    [[nodiscard]] bool isRepeatEnabled() const;
    void pressRepeat();
    void showRepeat();

    SectionTabs tabs_;
    WordButton ideas_;
    WordButton repeat_;
    juce::Label roleLabel_;
    RoleButton role_{roleEntries()};
    juce::Label moodLabel_;
    MoodPicker mood_;
    juce::Label gridLabel_;
    ValueMenu<GridStep> grid_;
    SectionDragButton drag_;
    PlaybackButtons playback_;
    ChordRow row_;
    std::function<void(std::vector<std::size_t> selected)> repeatPressed_;
    HoverScrollViewport viewport_;
    std::optional<session::SectionId> sectionId_;
    bool playing_ = false;
};

} // namespace guitarcomposer::plugin
