// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/progression/Slots.h"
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
    std::function<void(std::optional<session::SectionRole>)> onRoleChange;
    MoodPicker::Callbacks mood;
};

class SectionEditor final : public juce::Component
{
  public:
    SectionEditor(SectionTabs::Callbacks tabs, ChordRow::Callbacks row, RoleAndMoodCallbacks labels,
                  SectionDragButton::Callbacks drag, PlaybackButtons::Callbacks playback,
                  std::function<void(GridStep)> onGridChange, std::function<void(bool open)> onIdeasToggle,
                  std::function<void(std::vector<std::size_t> selected)> onRepeatClick);

    void setModel(SectionTabsModel tabs, ChordRowModel row, std::optional<progression::SlotRange> slotsToSelect);
    void setPlaying(bool playing);
    void setLoopEnabled(bool enabled);
    void setPlayhead(std::optional<double> writtenBeats);
    void setIdeasOpen(bool open);
    void finishTyping();
    bool openRepeatCount();
    void clearSelection();
    [[nodiscard]] bool hasSelection() const;
    [[nodiscard]] std::optional<progression::Chord> hoveredChord() const;
    void selectAndScrollTo(std::size_t slot);
    void setEditingChord(bool editing);
    [[nodiscard]] std::int32_t preferredHeight() const;
    [[nodiscard]] std::int32_t spaceAboveTabs() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> panelArea() const;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    [[nodiscard]] std::int32_t toolbarHeight() const;
    [[nodiscard]] std::int32_t scrollBarThickness() const;
    [[nodiscard]] ChordRow::Callbacks withEditorCallbacks(ChordRow::Callbacks row);
    [[nodiscard]] juce::Rectangle<std::int32_t> rectangleDragArea() const;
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
    std::function<void(std::vector<std::size_t> selected)> onRepeatClick_;
    HoverScrollViewport viewport_;
    std::optional<session::SectionId> sectionId_;
    bool playing_ = false;
};

} // namespace guitarcomposer::plugin
