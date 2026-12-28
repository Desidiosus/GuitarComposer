// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordEditor.h"

#include "plugin/EmbeddedData.h"
#include "plugin/chords/ChordText.h"
#include "plugin/chords/ShapeList.h"

#include <algorithm>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kChangeShapeStep = "Change chord shape";

} // namespace

ChordEditor::ChordEditor(GuitarComposerProcessor& processor, Callbacks callbacks)
    : processor_(processor), callbacks_(std::move(callbacks)), panel_(panelCallbacks())
{
}

EditChordPanel& ChordEditor::panel()
{
    return panel_;
}

EditChordPanel::Callbacks ChordEditor::panelCallbacks()
{
    return {.onShapeChange = [this](const progression::Chord& chord) { applyPendingShape(chord); },
            .onKeep =
                [this]
            {
                processor_.keepPendingSessionEdit();
                callbacks_.onEdit();
            },
            .onCancel = [this] { cancelPendingEdit(); },
            .onClose = [this] { close(); },
            .variantCards = callbacks_.variantCards};
}

void ChordEditor::open()
{
    open_ = true;
    panel_.setVisible(true);
    callbacks_.onOpenChange(true);
}

void ChordEditor::close()
{
    if (!std::exchange(open_, false))
    {
        return;
    }
    processor_.cancelPendingSessionEdit();
    panel_.setVisible(false);
    panel_.clearChord();
    callbacks_.onOpenChange(false);
    callbacks_.onEdit();
}

void ChordEditor::setState(const ChordsViewState& state, const std::optional<std::size_t> slotIndex,
                           const progression::ChordSlot* slot)
{
    if (!open_)
    {
        return;
    }
    auto chord = slotIndex && slot != nullptr ? editedChord(state, *slotIndex, *slot) : std::nullopt;
    if (!chord)
    {
        close();
        return;
    }
    slotIndex_ = *slotIndex;
    fretboardProfile_ = fretboardProfile(state);
    if (!chord->hasPendingEdit)
    {
        originalChord_ = slot->chord;
    }
    panel_.setChord(*std::move(chord));
}

std::optional<EditedChord> ChordEditor::editedChord(const ChordsViewState& state, const std::size_t slotIndex,
                                                    const progression::ChordSlot& slot) const
{
    if (!slot.chord)
    {
        return std::nullopt;
    }
    const auto display = displayOptionsOf(state.chordNames);
    auto name = progression::displayedName(*slot.chord, state.scale, embeddedCatalogue(), display);
    if (!name)
    {
        return std::nullopt;
    }
    auto shape = progression::displayedShape(*slot.chord, fretboardProfile(state));
    auto listProfile = state.profile;
    // Listed shapes must fit on the neck, or a pending one would lose its place in the list.
    listProfile.highestFret = std::min(listProfile.highestFret, state.fretboard.frets);
    auto nameText = slotLabel(slot, name, embeddedCatalogue(), display);
    return EditedChord{.slotIndex = slotIndex,
                       .name = *std::move(name),
                       .nameText = std::move(nameText),
                       .shape = shape ? std::optional(*std::move(shape)) : std::nullopt,
                       .context = {.catalogue = &embeddedCatalogue(),
                                   .library = &embeddedData().shapes,
                                   .profile = listProfile,
                                   .options = display},
                       .hasPendingEdit = processor_.hasPendingSessionEdit(),
                       .mirrored = state.leftHanded,
                       .scale = state.scale};
}

void ChordEditor::applyPendingShape(const progression::Chord& chord)
{
    callbacks_.onEditStart();
    applyPendingEdit(
        [&chord](std::optional<progression::Chord>& current)
        {
            if (current)
            {
                current = chord;
            }
        });
    callbacks_.onAudition(slotIndex_);
}

void ChordEditor::applyPendingEdit(const std::function<void(std::optional<progression::Chord>& chord)>& change)
{
    const auto id = processor_.currentSectionId();
    processor_.applyPendingSessionEdit(kChangeShapeStep,
                                       [&](session::Session& session)
                                       {
                                           const auto section = session::indexOf(session, id);
                                           if (!section || slotIndex_ >= session.sections[*section].slots.size())
                                           {
                                               return;
                                           }
                                           auto& chord = session.sections[*section].slots[slotIndex_].chord;
                                           change(chord);
                                           if (chord && originalChord_)
                                           {
                                               chord = originalIfSameShape(*chord, *originalChord_, fretboardProfile_);
                                           }
                                       });
    callbacks_.onEdit();
}

void ChordEditor::cancelPendingEdit()
{
    if (processor_.hasPendingSessionEdit())
    {
        processor_.cancelPendingSessionEdit();
        callbacks_.onEdit();
    }
}

} // namespace guitarcomposer::plugin
