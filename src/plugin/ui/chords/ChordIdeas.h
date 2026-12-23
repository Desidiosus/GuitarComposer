// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/session/Section.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/harmony/Suggest.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/PluginProcessor.h"
#include "plugin/chords/ScaleChips.h"
#include "plugin/ui/AuditionHandle.h"
#include "plugin/ui/chords/ChordCards.h"
#include "plugin/ui/chords/ChordsViewState.h"
#include "plugin/ui/chords/NextChordPopup.h"
#include "plugin/ui/chords/ScaleBar.h"

#include <functional>
#include <optional>
#include <span>

namespace guitarcomposer::plugin
{

class ChordIdeas
{
  public:
    struct Callbacks
    {
        std::function<void()> onEditStart;
        std::function<void()> onEdit;
        std::function<void()> onScaleNameClick;
        std::function<void(bool open)> onPopupOpenChange;
    };

    ChordIdeas(GuitarComposerProcessor& processor, Callbacks callbacks);

    [[nodiscard]] ScaleBar& scaleBar();
    [[nodiscard]] NextChordPopup& popup();

    void setState(const ChordsViewState& state, const progression::ChordSlot* selected);
    void setSelectedSlot(const progression::ChordSlot* slot);
    void setPopupOpen(bool open);
    void checkAuditionEnded();
    [[nodiscard]] std::optional<progression::Chord> takeDraggedChord();

  private:
    [[nodiscard]] ScaleBar::Callbacks scaleBarCallbacks();
    [[nodiscard]] ScaleBar::Model scaleBarModel(const ChordsViewState& state) const;
    [[nodiscard]] NextChordPopup::Callbacks popupCallbacks();
    [[nodiscard]] ChordCards::Callbacks cardCallbacks();
    [[nodiscard]] NextChordPopup::Model popupModel() const;
    void refreshPopup();
    [[nodiscard]] progression::Chord chipChord(const ScaleChip& chip) const;
    [[nodiscard]] MidiClip clipOf(std::span<const ScaleChip> chips) const;
    void playChip(const ScaleChip& chip) const;
    void playScaleRun(std::span<const ScaleChip> chips);

    GuitarComposerProcessor& processor_;
    Callbacks callbacks_;
    ScaleBar scaleBar_;
    NextChordPopup popup_;
    theory::SuggestionScope scope_ = theory::SuggestionScope::InScale;
    std::optional<theory::Scale> scale_;
    theory::DisplayOptions display_;
    std::optional<progression::ChordSlot> selected_;
    AuditionHandle scaleRun_;
    // Starting a drag can commit typing and change the scale, so a drop reads the chord from here.
    std::optional<progression::Chord> draggedChord_;
};

} // namespace guitarcomposer::plugin
