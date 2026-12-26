// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/RecordedChords.h"
#include "plugin/ui/chords/WorkAreaPanel.h"
#include "plugin/ui/components/HeaderMenuButton.h"
#include "plugin/ui/components/RecordButton.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/WordButton.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

class RecordPanel final : public juce::Component
{
  public:
    struct Model
    {
        std::vector<RecordedChord> chords;
        bool recording = false;
        bool playAsGuitarChords = true;
    };

    struct Callbacks
    {
        std::function<void(WorkAreaPanel panel)> onPanelChange;
        std::function<void()> onRecordClick;
        std::function<void(bool playAsGuitarChords)> onPlayAsGuitarChordsChange;
        std::function<void()> onClearClick;
        std::function<void(std::size_t chordIndex)> onPlay;
        std::function<void()> onSelect;
        std::function<void()> onHoveredChordChange;
        std::function<progression::Chord(std::size_t chordIndex)> chordForSection;
        std::function<void(const std::vector<std::size_t>& chordIndices)> onDelete;
        std::function<void(const std::vector<std::size_t>& chordIndices)> onDetectScale;
    };

    explicit RecordPanel(Callbacks callbacks);
    ~RecordPanel() override;

    void setModel(Model model);
    void clearSelection();
    [[nodiscard]] std::optional<std::size_t> hoveredChordIndex() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> headerArea() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  private:
    class ChipList;

    void scrollToLastRow();

    Callbacks callbacks_;
    HeaderMenuButton panelMenuButton_;
    RecordButton record_;
    juce::Label playAsGuitarChordsLabel_;
    Switch playAsGuitarChordsSwitch_;
    WordButton clear_{"Clear", WordButtonStyle::Raised};
    juce::Viewport viewport_;
    std::unique_ptr<ChipList> list_;
    juce::Rectangle<std::int32_t> header_;
};

} // namespace guitarcomposer::plugin
