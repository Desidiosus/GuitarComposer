// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/SketchView.h"

#include "engine/sketch/Moods.h"
#include "engine/sketch/SongScale.h"
#include "engine/sketch/Unroll.h"
#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/MidiImport.h"
#include "plugin/midi/SectionClip.h"
#include "plugin/sketch/ChordPlacement.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/sketch/SectionSelection.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/ui/SketchLayout.h"
#include "plugin/ui/Theme.h"

#include <memory>
#include <optional>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kAddRestStep = "Add rest";
constexpr std::string_view kTypeChordStep = "Type chord";
constexpr std::string_view kResizeChordStep = "Resize chord";
constexpr std::string_view kCopyChordStep = "Copy chord";
constexpr std::string_view kMoveChordStep = "Move chord";
constexpr std::string_view kMoveChordsStep = "Move chords";
constexpr std::string_view kCopyChordsStep = "Copy chords";
constexpr std::string_view kDeleteChordStep = "Delete chord";
constexpr std::string_view kDeleteChordsStep = "Delete chords";
constexpr std::string_view kCutChordsStep = "Cut chords";
constexpr std::string_view kPasteChordsStep = "Paste chords";
constexpr std::string_view kDoubleChordLengthsStep = "Double chord lengths";
constexpr std::string_view kHalveChordLengthsStep = "Halve chord lengths";
constexpr std::string_view kAddSectionStep = "Add section";
constexpr std::string_view kRenameSectionStep = "Rename section";
constexpr std::string_view kDuplicateSectionStep = "Duplicate section";
constexpr std::string_view kClearSectionStep = "Clear section";
constexpr std::string_view kDeleteSectionStep = "Delete section";
constexpr std::string_view kChangeRoleStep = "Change role";
constexpr std::string_view kChangeMoodStep = "Change mood";
constexpr std::string_view kChangeChordNotesStep = "Change chord notes";
constexpr std::string_view kPickChordStep = "Pick chord";
constexpr std::string_view kAddChordStep = "Add chord";
constexpr std::string_view kImportMidiStep = "Import MIDI";
constexpr auto kNoChordsInFile = "This file has no chords to import.";
constexpr auto kNoRoomForSection = "There's no room for another section.";
constexpr auto kSectionFull = "The section is full, so nothing was added.";
constexpr auto kWhichTrack = "This file has several tracks. Which one has the chords?";
constexpr auto kImportAction = "Import";
constexpr std::int32_t kImportProblemShownMs = 6000;
constexpr std::int32_t kPlaybackChecksPerSecond = 30;

ChordRowModel chordRowModel(const std::optional<theory::Scale>& scale, const sketch::Section& section,
                            const analysis::Meter& songMeter, const ChordNameSettings& chordNames, const GridStep grid)
{
    const auto display = displayOptionsOf(chordNames);
    ChordRowModel model{.section = section, .songMeter = songMeter, .slotTexts = {}, .grid = grid};
    for (const auto& slot : section.slots)
    {
        model.slotTexts.push_back(slotText(slot, scale, embeddedCatalogue(), display));
    }
    return model;
}

std::string_view deleteStepName(const std::size_t slotCount)
{
    return slotCount == 1 ? kDeleteChordStep : kDeleteChordsStep;
}

std::string_view scaleStepName(const LengthChange change)
{
    return change == LengthChange::Halve ? kHalveChordLengthsStep : kDoubleChordLengthsStep;
}

bool detectsSameScale(const sketch::Sketch& sketch, const sketch::Sketch& other)
{
    return sketch.scale == other.scale && sketch::chordsIn(sketch, {}) == sketch::chordsIn(other, {});
}

SectionTabsModel tabsModel(const sketch::Sketch& sketch, const sketch::SectionId open,
                           std::vector<sketch::SectionId> selected)
{
    SectionTabsModel model{.tabs = {}, .open = open, .selected = std::move(selected)};
    for (const auto& section : sketch.sections)
    {
        model.tabs.push_back({.id = section.id,
                              .name = section.name,
                              .role = section.role,
                              .cleared = sketch::isCleared(section),
                              .hasChords = sketch::hasChords(section)});
    }
    return model;
}

} // namespace

template <typename Change>
auto SketchView::editSectionWithId(const std::string_view stepName, const sketch::SectionId id, Change&& change) const
{
    return processor_.editSketch(stepName,
                                 [id, &change](sketch::Sketch& sketch)
                                 {
                                     using Result = std::invoke_result_t<Change&, sketch::Sketch&, std::size_t>;
                                     const auto index = sketch::indexOf(sketch, id);
                                     return index ? change(sketch, *index) : Result();
                                 });
}

template <typename Change> auto SketchView::editSection(const std::string_view stepName, Change&& change)
{
    const auto changeOpen = [&change](sketch::Sketch& sketch, const std::size_t index)
    { return change(sketch.sections[index]); };
    if constexpr (std::is_void_v<std::invoke_result_t<Change&, sketch::Section&>>)
    {
        editSectionWithId(stepName, processor_.openSection(), changeOpen);
        refresh();
    }
    else
    {
        const auto result = editSectionWithId(stepName, processor_.openSection(), changeOpen);
        refresh();
        return result;
    }
}

SketchView::SketchView(GuitarComposerProcessor& processor)
    : processor_(processor),
      fretboard_(embeddedTunings(),
                 {.tuningChosen = [this](const guitar::Tuning& tuning) { processor_.setTuning(tuning); },
                  .capoChosen = [this](const std::int32_t capo) { processor_.setCapo(capo); },
                  .noteClicked = [this](const FretClick& click)
                  { processor_.audition(MidiClip{.name = {}, .chords = {{click.midi}}}); },
                  .noteEdited = [this](const FretClick& click) { editNotesAt(click); }}),
      chordIdeas_(processor, chordIdeasCallbacks()),
      editor_(
          tabCallbacks(), chordRowCallbacks(), labelCallbacks(), sectionDragCallbacks(), playbackCallbacks(),
          [this](const GridStep grid)
          { processor_.userSettings().update([grid](UserSettings& settings) { settings.chordRow.grid = grid; }); },
          [this](const bool open) { chordIdeas_.setPopupOpen(open); }),
      scaleChoices_(processor, scaleChoicesCallbacks())
{
    addAndMakeVisible(scaleChoices_.panel());
    addAndMakeVisible(chordIdeas_.scaleBar());
    addAndMakeVisible(editor_);
    addAndMakeVisible(fretboard_);
    addChildComponent(chordIdeas_.popup());
    leaveFocusAlone(trackMenu_, TabStop::Keep);
    processor_.addChangeListener(this);
    refresh();
    playbackCheck_.startTimerHz(kPlaybackChecksPerSecond);
}

SketchView::~SketchView()
{
    processor_.removeChangeListener(this);
}

ChordRow::Callbacks SketchView::chordRowCallbacks()
{
    return {.auditioned = [this](const std::size_t slot) { audition(slot); },
            .restAdded =
                [this](const std::size_t boundary)
            {
                return editSection(kAddRestStep, [this, boundary](sketch::Section& section)
                                   { return sketch::insertNoChord(section, boundary, state_->songMeter); });
            },
            .deleted =
                [this](const std::vector<std::size_t>& slots)
            {
                editSection(deleteStepName(slots.size()),
                            [&slots](sketch::Section& section) { sketch::deleteSlots(section, slots); });
            },
            .cut = [this](const std::vector<std::size_t>& slots)
            { editSection(kCutChordsStep, [&slots](sketch::Section& section) { sketch::cutSlots(section, slots); }); },
            .pasted =
                [this](const std::optional<std::size_t> after, const std::vector<sketch::ChordSlot>& slots)
            {
                const auto pasted = editSection(kPasteChordsStep, [after, &slots](sketch::Section& section)
                                                { return sketch::pasteSlots(section, after, slots); });
                reportLeftOut(slots.size() - pasted.count);
                return pasted;
            },
            .lengthsScaled =
                [this](const std::vector<std::size_t>& slots, const LengthChange change)
            {
                editSection(scaleStepName(change), [&slots, change](sketch::Section& section)
                            { sketch::scaleSlots(section, slots, factorOf(change)); });
            },
            .typed = [this](const std::size_t index, const std::string& typed, const std::string& opened)
            { return type(index, typed, opened); },
            .checked = [this](const std::size_t index, const std::string& typed, const std::string& opened)
            { return problemWith(index, typed, opened); },
            .moved =
                [this](const std::size_t from, const RowDrop drop)
            {
                return editSection(kMoveChordStep,
                                   [from, drop](sketch::Section& section) { return moveToDrop(section, from, drop); });
            },
            .copied =
                [this](const std::size_t from, const RowDrop drop)
            {
                return editSection(kCopyChordStep,
                                   [from, drop](sketch::Section& section) { return copyToDrop(section, from, drop); });
            },
            .movedSeveral =
                [this](const std::vector<std::size_t>& from, const std::size_t boundary)
            {
                return editSection(kMoveChordsStep, [&from, boundary](sketch::Section& section)
                                   { return sketch::moveSlots(section, from, boundary); });
            },
            .copiedSeveral =
                [this](const std::vector<std::size_t>& from, const std::size_t boundary)
            {
                return editSection(kCopyChordsStep, [&from, boundary](sketch::Section& section)
                                   { return sketch::copySlots(section, from, boundary); });
            },
            .resizeStarted = [this] { processor_.beginSketchGesture(kResizeChordStep); },
            .resizedTo =
                [this](const std::size_t slot, const double lengthBeats, const double gridStepBeats)
            {
                editSection(kResizeChordStep, [slot, lengthBeats, gridStepBeats](sketch::Section& section)
                            { sketch::resizeSlot(section, slot, lengthBeats, gridStepBeats); });
            },
            .startMovedTo =
                [this](const std::size_t slot, const double startBeats, const double gridStepBeats)
            {
                editSection(kResizeChordStep, [slot, startBeats, gridStepBeats](sketch::Section& section)
                            { sketch::moveSlotStart(section, slot, startBeats, gridStepBeats); });
            },
            .resizeEnded = [this] { processor_.endSketchGesture(); },
            .selected = [this](const std::optional<std::size_t> slot) { select(slot); },
            .chipDropped = [this](const RowDrop drop) { dropChip(drop); },
            .fileDropped = [this](const juce::File& file, const std::size_t boundary)
            { importIntoRow(file, boundary); }};
}

SectionTabs::Callbacks SketchView::tabCallbacks()
{
    return {.opened = [this](const sketch::SectionId id) { openSection(id); },
            .selectionToggled =
                [this](const sketch::SectionId id)
            {
                selectedSections_ = toggledSelection(selectedSections_, id, processor_.openSection());
                refresh();
            },
            .detectAsked = [this](const sketch::SectionId id) { scaleChoices_.detectFrom({id}); },
            .added = [this] { addSection(); },
            .renamed = [this](const sketch::SectionId id, const std::string& name) { renameSection(id, name); },
            .duplicated = [this](const sketch::SectionId id) { duplicateSection(id); },
            .clearAsked = [this](const sketch::SectionId id) { askToClear(id); },
            .deleteAsked = [this](const sketch::SectionId id) { askToDelete(id); },
            .fileDropped = [this](const juce::File& file) { importAsSection(file); }};
}

SectionDragButton::Callbacks SketchView::sectionDragCallbacks() const
{
    return {.clip = [this] { return sectionClip(sectionOpenIn(*state_->sketch), state_->songMeter); },
            .bpm = [this] { return processor_.playbackTempo(); }};
}

PlaybackButtons::Callbacks SketchView::playbackCallbacks() const
{
    return {.play = [this] { processor_.playSection(); },
            .stop = [this] { processor_.stopSection(); },
            .loopChanged = [this](const bool loop) { processor_.setLoopSection(loop); }};
}

ChordIdeas::Callbacks SketchView::chordIdeasCallbacks()
{
    return {.editStarted = [this] { editor_.finishTyping(); },
            .edited = [this] { refresh(); },
            .scaleNameClicked = [this] { scaleChoices_.panel().scrollToCurrentScale(); },
            .popupOpenChanged = [this](const bool open) { editor_.showIdeasOpen(open); }};
}

ScaleChoices::Callbacks SketchView::scaleChoicesCallbacks()
{
    return {.editStarted = [this] { editor_.finishTyping(); }, .edited = [this] { refresh(); }};
}

void SketchView::showPlayback()
{
    editor_.showPlayback(processor_.sectionPlaying(), processor_.loopSection());
    scaleChoices_.showPlayback();
    chordIdeas_.showPlayback();
    const auto beat = processor_.sectionPlayingBeat();
    if (!beat || !state_)
    {
        editor_.showPlayhead(std::nullopt);
        return;
    }
    editor_.showPlayhead(sketch::writtenBeatAt(sectionOpenIn(*state_->sketch), state_->songMeter, *beat));
}

LabelCallbacks SketchView::labelCallbacks()
{
    return {.roleChosen = [this](const std::optional<sketch::SectionRole> role)
            { editSection(kChangeRoleStep, [role](sketch::Section& section) { section.role = role; }); },
            .mood = {.opened = [this] { processor_.beginSketchGesture(kChangeMoodStep); },
                     .toggled =
                         [this](const std::string& word)
                     {
                         editSection(kChangeMoodStep, [&word](sketch::Section& section)
                                     { section.moods = sketch::toggledMoods(section.moods, word); });
                     },
                     .closed =
                         [this]
                     {
                         processor_.endSketchGesture();
                         refresh();
                     }}};
}

const sketch::Section& SketchView::sectionOpenIn(const sketch::Sketch& sketch) const
{
    return sketch.sections[sketch::indexOf(sketch, processor_.openSection()).value_or(0)];
}

void SketchView::openSection(const sketch::SectionId id)
{
    editor_.finishTyping();
    processor_.setOpenSection(id);
    selectedSections_ = {id};
    refresh();
}

void SketchView::addAndOpen(const std::string_view stepName,
                            const std::function<std::optional<std::size_t>(sketch::Sketch&)>& add)
{
    editor_.finishTyping();
    const auto added =
        processor_.editSketch(stepName,
                              [&add](sketch::Sketch& sketch) -> std::optional<sketch::SectionId>
                              {
                                  const auto index = add(sketch);
                                  return index ? std::optional(sketch.sections[*index].id) : std::nullopt;
                              });
    if (added)
    {
        openSection(*added);
    }
}

void SketchView::addSection()
{
    addAndOpen(kAddSectionStep, [](sketch::Sketch& sketch) { return sketch::addSection(sketch); });
}

void SketchView::renameSection(const sketch::SectionId id, const std::string& name)
{
    editSectionWithId(kRenameSectionStep, id, [&name](sketch::Sketch& sketch, const std::size_t index)
                      { sketch::renameSection(sketch.sections[index], name); });
    refresh();
}

void SketchView::duplicateSection(const sketch::SectionId id)
{
    addAndOpen(kDuplicateSectionStep,
               [id](sketch::Sketch& sketch)
               {
                   const auto index = sketch::indexOf(sketch, id);
                   return index ? sketch::duplicateSection(sketch, *index) : std::nullopt;
               });
}

const sketch::Section* SketchView::sectionWithId(const sketch::SectionId id) const
{
    const auto& sketch = *state_->sketch;
    const auto index = sketch::indexOf(sketch, id);
    return index ? &sketch.sections[*index] : nullptr;
}

void SketchView::confirmFor(const sketch::SectionId id, Confirmation confirmation, std::function<void()> act)
{
    confirming_ = id;
    confirm_.show(*this, std::move(confirmation), std::move(act));
}

void SketchView::askToClear(const sketch::SectionId id)
{
    const auto* section = sectionWithId(id);
    if (section == nullptr)
    {
        return;
    }
    const auto message = "Clear " + juce::String(section->name) + "? Its chords, role and moods will be removed.";
    confirmFor(id, {.message = message, .action = "Clear"},
               [this, id]
               {
                   editor_.finishTyping();
                   editSectionWithId(kClearSectionStep, id, [](sketch::Sketch& sketch, const std::size_t index)
                                     { sketch::clearSection(sketch.sections[index]); });
                   refresh();
               });
}

void SketchView::askToDelete(const sketch::SectionId id)
{
    const auto* section = sectionWithId(id);
    if (section == nullptr)
    {
        return;
    }
    if (sketch::isCleared(*section))
    {
        deleteSection(id);
        return;
    }
    const auto message = "Delete " + juce::String(section->name) + "? Its chords, role and moods go with it.";
    confirmFor(id, {.message = message, .action = "Delete"}, [this, id] { deleteSection(id); });
}

void SketchView::deleteSection(const sketch::SectionId id)
{
    editor_.finishTyping();
    editSectionWithId(kDeleteSectionStep, id, [](sketch::Sketch& sketch, const std::size_t index)
                      { return sketch::deleteSection(sketch, index); });
    refresh();
}

SketchView::CheckedEntry SketchView::checkEntry(const sketch::Sketch& sketch, const std::size_t index,
                                                const std::string& typed, const std::string& opened) const
{
    const auto& slots = sectionOpenIn(sketch).slots;
    std::optional<theory::Chord> shown;
    if (index < slots.size() && slots[index].chord)
    {
        shown =
            sketch::shownChord(*slots[index].chord, state_->scale, embeddedCatalogue(), processor_.displayOptions());
    }

    const auto outcome = readTyping(typed, opened, shown);
    if (const auto* problem = std::get_if<TypingProblem>(&outcome))
    {
        return *problem;
    }
    if (std::holds_alternative<TypedRest>(outcome))
    {
        return TypedRest{};
    }
    if (const auto* name = std::get_if<TypedName>(&outcome))
    {
        auto chord = sketch::chordFromName(name->chord, embeddedCatalogue(), processor_.guitarSetup());
        if (!sketch::hasPlayableNotes(chord))
        {
            return TypingProblem{std::string(kTooManyNotesMessage)};
        }
        return chord;
    }
    return TypedUnchanged{};
}

std::optional<std::string> SketchView::problemIn(const CheckedEntry& entry)
{
    if (const auto* problem = std::get_if<TypingProblem>(&entry))
    {
        return problem->message;
    }
    return std::nullopt;
}

std::optional<std::string> SketchView::problemWith(const std::size_t index, const std::string& typed,
                                                   const std::string& opened) const
{
    return problemIn(checkEntry(*processor_.sketch(), index, typed, opened));
}

std::optional<std::string> SketchView::type(const std::size_t index, const std::string& typed,
                                            const std::string& opened)
{
    const auto sketch = processor_.sketch();
    const auto entry = checkEntry(*sketch, index, typed, opened);
    if (auto problem = problemIn(entry))
    {
        return problem;
    }
    if (std::holds_alternative<TypedRest>(entry))
    {
        const auto step = index < sectionOpenIn(*sketch).slots.size() ? kTypeChordStep : kAddRestStep;
        editSection(step, [this, index](sketch::Section& section)
                    { applyTyping(section, index, std::nullopt, state_->songMeter); });
    }
    else if (const auto* chord = std::get_if<sketch::SketchChord>(&entry))
    {
        editSection(kTypeChordStep, [this, index, chord](sketch::Section& section)
                    { applyTyping(section, index, *chord, state_->songMeter); });
    }
    return std::nullopt;
}

void SketchView::audition(const std::size_t slot) const
{
    const auto sketch = processor_.sketch();
    if (const auto& slots = sectionOpenIn(*sketch).slots; slot < slots.size() && slots[slot].chord)
    {
        processor_.audition(MidiClip{.name = {}, .chords = {slots[slot].chord->midiNotes}});
    }
}

void SketchView::undo()
{
    travelHistory([this] { processor_.undo(); });
}

void SketchView::redo()
{
    travelHistory([this] { processor_.redo(); });
}

void SketchView::travelHistory(const std::function<void()>& travel)
{
    // Undoing mid-drag would change the chips and the chord row under the pointer.
    if (isDragAndDropActiveIn(*this))
    {
        return;
    }
    editor_.finishTyping();
    travel();
    refresh();
}

void SketchView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    if (processor_.changeCount() != refreshedAtChange_)
    {
        refresh();
    }
}

void SketchView::dismissConfirmWithoutSection(const sketch::Sketch& sketch)
{
    if (confirming_ && !sketch::indexOf(sketch, *confirming_))
    {
        confirming_.reset();
        confirm_.close();
    }
}

void SketchView::dismissImportOnSketchChange(const SketchViewState& state)
{
    if (!confirming_ && state_ && (state.sketch != state_->sketch || state.open != state_->open))
    {
        confirm_.close();
    }
}

SketchViewState SketchView::readViewState() const
{
    auto state = processor_.userSettings().read(
        [](const UserSettings& stored)
        {
            return SketchViewState{.hand = stored.hand,
                                   .fretboard = stored.fretboard,
                                   .leftHanded = stored.leftHanded,
                                   .chordNames = stored.chordNames,
                                   .chordRow = stored.chordRow,
                                   .profile = {},
                                   .sketch = {},
                                   .scale = {},
                                   .open = {},
                                   .selected = {},
                                   .colour = {},
                                   .scaleRanking = {},
                                   .songMeter = {}};
        });
    state.profile = processor_.profileWith(state.hand);
    state.sketch = processor_.sketch();
    state.open = processor_.openSection();
    state.scale = songScaleOf(*state.sketch);
    state.colour = processor_.scaleColour();
    state.scaleRanking = processor_.scaleRanking();
    state.songMeter = processor_.songMeter();
    return state;
}

// Resizing a chord sends a change per mouse move, so detection runs only when the chords change.
std::optional<theory::Scale> SketchView::songScaleOf(const sketch::Sketch& sketch) const
{
    if (state_ && detectsSameScale(*state_->sketch, sketch))
    {
        return state_->scale;
    }
    return sketch::songScale(sketch, embeddedCatalogue());
}

void SketchView::select(const std::optional<std::size_t> slot)
{
    selected_ = slot;
    if (state_)
    {
        chordIdeas_.showSelected(selectedSlot(*state_));
        showSelectedChord();
    }
}

void SketchView::editNotesAt(const FretClick& click)
{
    editor_.finishTyping();
    if (!selected_ || !state_)
    {
        return;
    }
    const auto slot = *selected_;
    const auto board = boardOf(*state_);
    editSection(kChangeChordNotesStep,
                [&](sketch::Section& section)
                {
                    if (slot < section.slots.size())
                    {
                        auto& chord = section.slots[slot].chord;
                        chord = sketch::editedAt(chord, {.string = click.string, .fret = click.fret}, board,
                                                 embeddedCatalogue());
                    }
                });
    audition(slot);
}

guitar::Profile SketchView::boardOf(const SketchViewState& state)
{
    auto board = state.profile;
    board.highestFret = state.fretboard.frets;
    return board;
}

const sketch::ChordSlot* SketchView::selectedSlot(const SketchViewState& state) const
{
    const auto& slots = sectionOpenIn(*state.sketch).slots;
    return selected_ && *selected_ < slots.size() ? &slots[*selected_] : nullptr;
}

std::optional<SelectedChord> SketchView::selectedChord(const SketchViewState& state) const
{
    const auto* slot = selectedSlot(state);
    if (!slot)
    {
        return std::nullopt;
    }
    if (!slot->chord)
    {
        return SelectedChord{};
    }
    const auto shape = sketch::shownShape(*slot->chord, boardOf(state));
    return SelectedChord{.midiNotes = slot->chord->midiNotes,
                         .played = shape ? std::optional(*shape) : std::nullopt,
                         .problem = shape ? std::nullopt : std::optional(shape.error())};
}

// ReSharper disable CppUseStructuredBinding
FretboardModel SketchView::fretboardModel(const SketchViewState& state) const
{
    const auto& profile = state.profile;
    const auto& look = state.fretboard;
    return {.tuning = profile.tuning,
            .neck = {.capo = profile.capo,
                     .highestFret = look.frets,
                     .spacing = look.spacing,
                     .capoLook = look.capo,
                     .leftHanded = state.leftHanded},
            .highestCapo = highestCapoBelow(profile.highestFret),
            .scale = state.scale,
            .display = displayOptionsOf(state.chordNames),
            .colour = look.colour,
            .selected = selectedChord(state)};
}
// ReSharper restore CppUseStructuredBinding

void SketchView::showSelectedChord()
{
    const auto model = fretboardModel(*state_);
    fretboard_.setModel(model);
    if (!model.selected || !model.selected->played)
    {
        scrolledSelection_.reset();
        return;
    }
    if (const Selection selection{.open = state_->open, .slot = selected_}; selection != scrolledSelection_)
    {
        fretboard_.scrollToShow(*model.selected->played);
        scrolledSelection_ = selection;
    }
}

void SketchView::refresh()
{
    refreshedAtChange_ = processor_.changeCount();
    showPlayback();
    auto state = readViewState();
    dismissConfirmWithoutSection(*state.sketch);
    dismissImportOnSketchChange(state);
    keepSectionChoices(state);
    if (state == state_)
    {
        return;
    }
    state_ = std::move(state);
    editor_.setModel(tabsModel(*state_->sketch, state_->open, state_->selected),
                     chordRowModel(state_->scale, sectionOpenIn(*state_->sketch), state_->songMeter, state_->chordNames,
                                   state_->chordRow.grid));
    chordIdeas_.show(*state_, selectedSlot(*state_));
    scaleChoices_.show(*state_);
    showSelectedChord();
    resized();
}

void SketchView::keepSectionChoices(SketchViewState& state)
{
    selectedSections_ = stillSelected(selectedSections_, *state.sketch, state.open);
    state.selected = selectedSections_;
}

void SketchView::showImportProblem(const juce::String& message)
{
    importProblem_.showWithoutNotch(editor_, message);
    importProblemTimeout_.startTimer(kImportProblemShownMs);
}

void SketchView::startImport()
{
    importProblem_.dismiss();
    editor_.finishTyping();
}

void SketchView::importChosenTrack(const juce::File& file, TrackImport import)
{
    auto contents = readMidiFile(file);
    if (!contents)
    {
        showImportProblem(contents.error());
        return;
    }
    if (contents->tracks.size() == 1)
    {
        import(*contents, 0);
        return;
    }
    askForTrack(std::make_shared<const MidiFileContents>(std::move(*contents)), std::move(import));
}

void SketchView::askForTrack(std::shared_ptr<const MidiFileContents> contents, TrackImport import)
{
    trackMenu_.setItems(
        trackOptions(*contents) |
        std::views::transform(
            [](TrackOption option)
            { return ValueMenu<TrackChoice>::Entry{.value = option.track, .label = std::move(option.label)}; }) |
        std::ranges::to<std::vector>());
    trackMenu_.setValue(busiestTrack(*contents));
    confirming_.reset();
    confirm_.show(*this, {.message = kWhichTrack, .action = kImportAction, .choice = &trackMenu_},
                  [this, contents = std::move(contents), import = std::move(import)]
                  {
                      if (const auto track = trackMenu_.selectedValue())
                      {
                          import(*contents, *track);
                      }
                  });
}

std::optional<ImportedSlots> SketchView::slotsToImport(const MidiFileContents& contents, const TrackChoice track,
                                                       const std::size_t room)
{
    auto imported = importedSlots(contents, track, gridStepBeats(state_->chordRow.grid), room, embeddedCatalogue(),
                                  processor_.displayOptions(), processor_.guitarSetup());
    if (imported.slots.empty())
    {
        showImportProblem(kNoChordsInFile);
        return std::nullopt;
    }
    return imported;
}

void SketchView::importAsSection(const juce::File& file)
{
    startImport();
    if (sketch::isFull(*processor_.sketch()))
    {
        showImportProblem(kNoRoomForSection);
        return;
    }
    importChosenTrack(file, [this, file](const MidiFileContents& contents, const TrackChoice track)
                      { addImportedSection(file, contents, track); });
}

void SketchView::addImportedSection(const juce::File& file, const MidiFileContents& contents, const TrackChoice track)
{
    const auto imported = slotsToImport(contents, track, sketch::kMaxSlotsPerSection);
    if (!imported)
    {
        return;
    }
    const auto ownMeter = sectionMeterFor(imported->meter, state_->songMeter);
    addAndOpen(kImportMidiStep,
               [&](sketch::Sketch& sketch)
               {
                   sketch::Section section{.name = sectionNameFor(file), .meter = ownMeter};
                   sketch::insertSlots(section, 0, imported->slots);
                   return sketch::addSection(sketch, std::move(section));
               });
    reportLeftOut(imported->leftOut);
}

void SketchView::importIntoRow(const juce::File& file, const std::size_t boundary)
{
    startImport();
    if (sketch::isFull(sectionOpenIn(*processor_.sketch())))
    {
        showImportProblem(kSectionFull);
        return;
    }
    importChosenTrack(file, [this, boundary](const MidiFileContents& contents, const TrackChoice track)
                      { insertImported(boundary, contents, track); });
}

void SketchView::insertImported(const std::size_t boundary, const MidiFileContents& contents, const TrackChoice track)
{
    const auto room = sketch::freeSlots(sectionOpenIn(*processor_.sketch()));
    const auto imported = slotsToImport(contents, track, room);
    if (!imported)
    {
        return;
    }
    editSection(kImportMidiStep,
                [&](sketch::Section& section) { return sketch::insertSlots(section, boundary, imported->slots); });
    reportLeftOut(imported->leftOut);
}

void SketchView::reportLeftOut(const std::size_t leftOut)
{
    if (leftOut > 0)
    {
        showImportProblem(leftOutMessage(leftOut));
    }
}

void SketchView::dropChip(const RowDrop drop)
{
    const auto chord = chordIdeas_.takeDraggedChord();
    if (!chord)
    {
        return;
    }
    const bool placed =
        editSection(drop.kind == DropKind::Replace ? kPickChordStep : kAddChordStep, [&](sketch::Section& section)
                    { return placeDroppedChord(section, drop, *chord, state_->songMeter); });
    if (placed)
    {
        editor_.selectAndShow(drop.index);
    }
}

void SketchView::lookAndFeelChanged()
{
    resized();
}

void SketchView::resized()
{
    const auto content = viewContent(*this);
    auto& scaleBar = chordIdeas_.scaleBar();
    auto& popup = chordIdeas_.popup();
    const auto layout = layOutSketch({.top = content.getY(), .height = content.getHeight()},
                                     {.scaleBar = scaleBar.preferredHeight(),
                                      .section = editor_.preferredHeight(),
                                      .spaceAboveTabs = editor_.spaceAboveTabs(),
                                      .neck = fretboard_.preferredHeight(),
                                      .chordIdeas = popup.preferredHeight()});
    const auto fullWidth = [&content](const SketchBand band)
    { return content.withY(band.top).withHeight(band.height); };
    scaleChoices_.panel().setBounds(fullWidth(layout.work));
    scaleBar.setBounds(fullWidth(layout.scaleBar));
    editor_.setBounds(fullWidth(layout.section));
    fretboard_.setBounds(fullWidth(layout.neck));
    popup.setBounds(fullWidth(layout.chordIdeas));
}

} // namespace guitarcomposer::plugin
