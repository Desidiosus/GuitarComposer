// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/progression/Chord.h"
#include "engine/progression/ChordSlot.h"
#include "plugin/PendingSectionEdit.h"
#include "plugin/PluginProcessor.h"
#include "plugin/ui/chords/ChordsViewState.h"
#include "plugin/ui/chords/EditChordPanel.h"

#include <cstddef>
#include <functional>
#include <optional>

namespace guitarcomposer::plugin
{

class ChordEditor
{
  public:
    struct Callbacks
    {
        std::function<void()> onEditStart;
        std::function<void()> onEdit;
        std::function<void(std::size_t slot)> onAudition;
        std::function<void(bool open)> onOpenChange;
        ChordCards::Callbacks variantCards;
    };

    ChordEditor(GuitarComposerProcessor& processor, Callbacks callbacks);

    [[nodiscard]] EditChordPanel& panel();

    [[nodiscard]] bool isOpen() const { return open_; }
    void open();
    void close();
    /// Closes the editor when \p slot has no chord.
    void setState(const ChordsViewState& state, std::optional<std::size_t> slotIndex,
                  const progression::ChordSlot* slot);
    [[nodiscard]] bool hasPendingEdit() const;
    void changeChordInPendingEdit(const std::function<void(std::optional<progression::Chord>& chord)>& change);
    void cancelPendingEdit();

  private:
    [[nodiscard]] EditChordPanel::Callbacks panelCallbacks();
    [[nodiscard]] std::optional<EditedChord> editedChord(const ChordsViewState& state, std::size_t slotIndex,
                                                         const progression::ChordSlot& slot) const;
    void applyPendingShape(const progression::Chord& chord);

    GuitarComposerProcessor& processor_;
    Callbacks callbacks_;
    EditChordPanel panel_;
    bool open_ = false;
    std::size_t slotIndex_ = 0;
    std::optional<progression::Chord> originalChord_;
    guitar::Profile fretboardProfile_;
    std::optional<PendingSectionEdit> pendingEdit_;
};

} // namespace guitarcomposer::plugin
