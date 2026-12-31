// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordIdeas.h"

#include "plugin/EmbeddedData.h"
#include "plugin/chords/ChordText.h"
#include "plugin/chords/Suggestions.h"
#include "plugin/midi/MidiClip.h"

#include <utility>

namespace guitarcomposer::plugin
{

ChordIdeas::ChordIdeas(GuitarComposerProcessor& processor, Callbacks callbacks)
    : processor_(processor), callbacks_(std::move(callbacks)), scaleBar_(scaleBarCallbacks()), popup_(popupCallbacks()),
      scaleRun_(processor, [this] { scaleBar_.setPlaying(false); })
{
}

ScaleBar& ChordIdeas::scaleBar()
{
    return scaleBar_;
}

NextChordPopup& ChordIdeas::popup()
{
    return popup_;
}

std::optional<progression::Chord> ChordIdeas::hoveredChord() const
{
    return hoveredChord_;
}

void ChordIdeas::setState(const ChordsViewState& state, const progression::ChordSlot* selected)
{
    scale_ = state.scale;
    display_ = displayOptionsOf(state.chordNames);
    scaleBar_.setModel(scaleBarModel(state));
    setSelectedSlot(selected);
}

void ChordIdeas::setSelectedSlot(const progression::ChordSlot* slot)
{
    selected_ = slot ? std::optional(*slot) : std::nullopt;
    refreshPopup();
}

void ChordIdeas::setPopupOpen(const bool open)
{
    popup_.setVisible(open);
    refreshPopup();
    callbacks_.onPopupOpenChange(open);
}

ScaleBar::Callbacks ChordIdeas::scaleBarCallbacks()
{
    return {.onPlay = [this](const std::span<const ScaleChip> chips) { playScaleRun(chips); },
            .onStop = [this] { scaleRun_.stop(); },
            .cards = cardCallbacks(),
            .onNameClick = [this] { callbacks_.onScaleNameClick(); },
            .onChordTypeChange =
                [this](const ScaleChordType chordType)
            {
                processor_.store().changeSettings([chordType](ProjectSettings& settings)
                                                  { settings.scaleChordType = chordType; });
            }};
}

ScaleBar::Model ChordIdeas::scaleBarModel(const ChordsViewState& state) const
{
    if (!state.scale)
    {
        return {};
    }
    return {.scaleName = theory::formatKey(*state.scale, display_.accidentals),
            .detected = !state.session->scale,
            .chordType = state.scaleChordType,
            .chips = scaleChips(*state.scale, state.scaleChordType, embeddedCatalogue(), display_)};
}

NextChordPopup::Callbacks ChordIdeas::popupCallbacks()
{
    return {.onScopeChange =
                [this](const theory::SuggestionScope scope)
            {
                scope_ = scope;
                refreshPopup();
            },
            .onClose = [this] { setPopupOpen(false); },
            .cards = cardCallbacks()};
}

ChordCards::Callbacks ChordIdeas::cardCallbacks()
{
    return {.onClick = [this](const ScaleChip& chip) { playChip(chip); },
            .chordOf = [this](const ScaleChip& chip) { return chipChord(chip); },
            .onDragStart = [this] { callbacks_.onEditStart(); },
            .onHoveredChordChange =
                [this](std::optional<progression::Chord> chord)
            {
                hoveredChord_ = std::move(chord);
                callbacks_.onHoveredChordChange();
            }};
}

NextChordPopup::Model ChordIdeas::popupModel() const
{
    NextChordPopup::Model model{.seedName = {}, .scope = scope_, .chips = {}, .hasScale = scale_.has_value()};
    if (!selected_ || !selected_->chord)
    {
        return model;
    }
    const auto& catalogue = embeddedCatalogue();
    const auto seed = progression::displayedName(*selected_->chord, scale_, catalogue, display_);
    if (!seed)
    {
        return model;
    }
    model.seedName = slotLabel(*selected_, seed, catalogue, display_);
    if (scale_)
    {
        model.chips = suggestionChips(*seed, *scale_, scope_, catalogue, display_);
    }
    return model;
}

void ChordIdeas::refreshPopup()
{
    if (popup_.isVisible())
    {
        popup_.setModel(popupModel());
    }
}

progression::Chord ChordIdeas::chipChord(const ScaleChip& chip) const
{
    return progression::chordFromName(chip.chord, embeddedCatalogue(), processor_.guitarSetup());
}

MidiClip ChordIdeas::clipOf(const std::span<const ScaleChip> chips) const
{
    MidiClip clip{.name = {}, .chords = {}};
    for (const auto& chip : chips)
    {
        clip.chords.push_back(chipChord(chip).midiNotes);
    }
    return clip;
}

void ChordIdeas::playChip(const ScaleChip& chip) const
{
    processor_.playback().audition(clipOf(std::span(&chip, 1)));
}

void ChordIdeas::playScaleRun(const std::span<const ScaleChip> chips)
{
    scaleRun_.play(clipOf(chips));
    scaleBar_.setPlaying(true);
}

void ChordIdeas::checkAuditionEnded()
{
    scaleRun_.checkEnded();
}

} // namespace guitarcomposer::plugin
