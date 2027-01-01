// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordEditor.h"

#include "engine/progression/SectionEdit.h"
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
            .onToggleKnown =
                [this](const guitar::LibraryCard& card)
            {
                processor_.userSettings().setShapeKnown(guitar::ShapeId::of(card.shape, fretboardProfile_.tuning),
                                                        !card.known);
            },
            .onKnownShapesOnlyChange =
                processor_.userSettings().setterFor([](auto& settings) -> auto& { return settings.knownShapesOnly; }),
            .onKeep = [this] { pendingEdit_->keep(); },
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
    cancelPendingEdit();
    panel_.setVisible(false);
    panel_.clearChord();
    callbacks_.onOpenChange(false);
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
                       .knownShapes = state.knownShapes,
                       .knownShapesOnly = state.knownShapesOnly,
                       .hasPendingEdit = hasPendingEdit(),
                       .mirrored = state.leftHanded,
                       .scale = state.scale};
}

void ChordEditor::applyPendingShape(const progression::Chord& chord)
{
    callbacks_.onEditStart();
    changeChordInPendingEdit(chord);
    callbacks_.onAudition(slotIndex_);
}

bool ChordEditor::hasPendingEdit() const
{
    return pendingEdit_ && pendingEdit_->isPending();
}

void ChordEditor::changeChordInPendingEdit(std::optional<progression::Chord> chord)
{
    if (!hasPendingEdit())
    {
        pendingEdit_.emplace(processor_.store(), kChangeShapeStep, session::PendingEditKind::CancelledAtEnd);
    }
    if (chord && originalChord_)
    {
        chord = originalIfSameShape(*chord, *originalChord_, fretboardProfile_);
    }
    const progression::ReplaceChord edit{.index = slotIndex_, .chord = std::move(chord)};
    pendingEdit_->change([&](session::Section& section)
                         { progression::applyEditInPlace(section, edit, processor_.songMeter()); });
}

void ChordEditor::cancelPendingEdit()
{
    if (hasPendingEdit())
    {
        pendingEdit_->end();
    }
}

} // namespace guitarcomposer::plugin
