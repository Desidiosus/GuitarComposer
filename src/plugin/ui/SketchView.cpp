// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/SketchView.h"

#include "engine/sketch/Moods.h"
#include "engine/sketch/SongScale.h"
#include "engine/sketch/Unroll.h"
#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/MidiImport.h"
#include "plugin/midi/ScaleRun.h"
#include "plugin/midi/SectionClip.h"
#include "plugin/sketch/ChordPlacement.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/sketch/ScaleChips.h"
#include "plugin/sketch/Suggestions.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <optional>
#include <span>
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
constexpr std::string_view kChangeScaleStep = "Change scale";
constexpr std::string_view kDetectScaleStep = "Detect scale";
constexpr std::string_view kImportMidiStep = "Import MIDI";
constexpr auto kNoChordsInFile = "This file has no chords to import.";
constexpr auto kNoRoomForSection = "There's no room for another section.";
constexpr auto kSectionFull = "The section is full, so nothing was added.";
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

std::vector<std::string> sectionNames(const sketch::Sketch& sketch, const std::vector<sketch::SectionId>& ids)
{
    std::vector<std::string> names;
    for (const auto& section : sketch.sections)
    {
        if (std::ranges::contains(ids, section.id))
        {
            names.push_back(section.name);
        }
    }
    return names;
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
      scaleBar_(scaleBarCallbacks()),
      editor_(
          tabCallbacks(), chordRowCallbacks(), labelCallbacks(), sectionDragCallbacks(), playbackCallbacks(),
          [this](const GridStep grid)
          { processor_.userSettings().update([grid](UserSettings& settings) { settings.chordRow.grid = grid; }); },
          [this](const bool open) { setNextChordIdeasOpen(open); }),
      scalesPanel_(scalesPanelCallbacks(), embeddedCatalogue()), nextChordPopup_(nextChordCallbacks())
{
    addAndMakeVisible(fretboard_);
    addAndMakeVisible(scaleBar_);
    addAndMakeVisible(editor_);
    addAndMakeVisible(bottomPanel_);
    addChildComponent(nextChordPopup_);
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
    return {
        .auditioned = [this](const std::size_t slot) { audition(slot); },
        .restAdded =
            [this](const std::size_t boundary)
        {
            return editSection(kAddRestStep, [this, boundary](sketch::Section& section)
                               { return sketch::insertNoChord(section, boundary, state_->songMeter); });
        },
        .deleted = [this](const std::size_t slot)
        { editSection("Delete chord", [slot](sketch::Section& section) { sketch::deleteSlot(section, slot); }); },
        .typed = [this](const std::size_t index, const std::string& typed, const std::string& opened)
        { return type(index, typed, opened); },
        .checked = [this](const std::size_t index, const std::string& typed, const std::string& opened)
        { return problemWith(index, typed, opened); },
        .moved = [this](const std::size_t from, const std::size_t to)
        { editSection("Move chord", [from, to](sketch::Section& section) { sketch::moveSlot(section, from, to); }); },
        .copied =
            [this](const std::size_t from, const std::size_t to)
        {
            bool copied = false;
            editSection(kCopyChordStep, [from, to, &copied](sketch::Section& section)
                        { copied = sketch::copySlot(section, from, to); });
            return copied;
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
        .fileDropped = [this](const juce::File& file, const std::size_t boundary) { importIntoRow(file, boundary); }};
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
            .detectAsked = [this](const sketch::SectionId id) { detectScaleFrom({id}); },
            .added = [this] { addSection(); },
            .renamed = [this](const sketch::SectionId id, const std::string& name) { renameSection(id, name); },
            .duplicated = [this](const sketch::SectionId id) { duplicateSection(id); },
            .clearAsked = [this](const sketch::SectionId id) { askToClear(id); },
            .deleteAsked = [this](const sketch::SectionId id) { askToDelete(id); },
            .fileDropped = [this](const juce::File& file) { importAsSection(file); }};
}

SectionDragButton::Callbacks SketchView::sectionDragCallbacks()
{
    return {.clip = [this] { return sectionClip(sectionOpenIn(*state_->sketch), state_->songMeter); },
            .bpm = [this] { return processor_.playbackTempo(); }};
}

PlaybackButtons::Callbacks SketchView::playbackCallbacks()
{
    return {.play = [this] { processor_.playSection(); },
            .stop = [this] { processor_.stopSection(); },
            .loopChanged = [this](const bool loop) { processor_.setLoopSection(loop); }};
}

void SketchView::showPlayback()
{
    editor_.showPlayback(processor_.sectionPlaying(), processor_.loopSection());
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
        confirm_.dismiss();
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
                                   .rankedBy = {},
                                   .colour = {},
                                   .songMeter = {}};
        });
    state.profile = processor_.profileWith(state.hand);
    state.sketch = processor_.sketch();
    state.open = processor_.openSection();
    state.scale = songScaleOf(*state.sketch);
    state.colour = processor_.scaleColour();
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

NextChordPopup::Model SketchView::nextChordModel(const SketchViewState& state) const
{
    NextChordPopup::Model model{
        .seedName = {}, .pool = suggestionPool_, .chips = {}, .hasScale = state.scale.has_value()};
    const auto* slot = selectedSlot(state);
    if (!slot || !slot->chord)
    {
        return model;
    }
    const auto& catalogue = embeddedCatalogue();
    const auto display = displayOptionsOf(state.chordNames);
    const auto seed = sketch::shownChord(*slot->chord, state.scale, catalogue, display);
    if (!seed)
    {
        return model;
    }
    model.seedName = slotLabel(*slot, seed, catalogue, display);
    if (state.scale)
    {
        model.chips = suggestionChips(*seed, *state.scale, suggestionPool_, catalogue, display);
    }
    return model;
}

NextChordPopup::Callbacks SketchView::nextChordCallbacks()
{
    return {.poolChosen =
                [this](const theory::SuggestionPool pool)
            {
                suggestionPool_ = pool;
                refreshNextChordIdeas();
            },
            .closed = [this] { setNextChordIdeasOpen(false); },
            .cards = chordCardCallbacks()};
}

void SketchView::setNextChordIdeasOpen(const bool open)
{
    nextChordPopup_.setVisible(open);
    refreshNextChordIdeas();
    editor_.showIdeasOpen(open);
}

void SketchView::refreshNextChordIdeas()
{
    if (nextChordPopup_.isVisible())
    {
        nextChordPopup_.setModel(nextChordModel(*state_));
    }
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
    refreshNextChordIdeas();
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
    keepSectionChoices(state);
    if (state == state_)
    {
        return;
    }
    const bool rowsChanged = !state_ || state_->rankedBy != state.rankedBy || rerankedByChords(state);
    state_ = std::move(state);
    editor_.setModel(tabsModel(*state_->sketch, state_->open, state_->selected),
                     chordRowModel(state_->scale, sectionOpenIn(*state_->sketch), state_->songMeter, state_->chordNames,
                                   state_->chordRow.grid));
    scaleBar_.setModel(scaleBarModel(*state_));
    if (rowsChanged)
    {
        showScaleRows();
    }
    else
    {
        scalesPanel_.setStatus(state_->scale, rankedByLine(), detectChoicesNow());
    }
    showSelectedChord();
    resized();
}

// A picked scale keeps the list still while the chords change.
bool SketchView::rerankedByChords(const SketchViewState& state) const
{
    return !state.sketch->scale && rankedChords_ != sketch::chordsIn(*state.sketch, state.rankedBy);
}

void SketchView::keepSectionChoices(SketchViewState& state)
{
    selectedSections_ = stillSelected(selectedSections_, *state.sketch, state.open);
    rankedBy_ = existingSections(rankedBy_, *state.sketch);
    state.selected = selectedSections_;
    state.rankedBy = rankedBy_;
}

ScaleBar::Model SketchView::scaleBarModel(const SketchViewState& state)
{
    if (!state.scale)
    {
        return {};
    }
    const auto display = displayOptionsOf(state.chordNames);
    return {.scaleName = theory::formatKey(*state.scale, display.accidentals),
            .detected = !state.sketch->scale,
            .colour = state.colour,
            .chips = scaleChips(*state.scale, state.colour, embeddedCatalogue(), display)};
}

ScaleBar::Callbacks SketchView::scaleBarCallbacks()
{
    return {.played = [this](const std::span<const ScaleChip> chips) { playChips(chips); },
            .cards = chordCardCallbacks(),
            .nameClicked =
                [this]
            {
                bottomPanel_.show(BottomTab::Scales);
                scalesPanel_.scrollToCurrentScale();
            },
            .colourChosen =
                [this](const ScaleColour colour)
            {
                processor_.setScaleColour(colour);
                refresh();
            }};
}

ChordCards::Callbacks SketchView::chordCardCallbacks()
{
    return {.clicked = [this](const ScaleChip& chip) { playChips(std::span(&chip, 1)); },
            .dragStarted =
                [this](const ScaleChip& chip)
            {
                draggedChord_ = chipChord(chip);
                editor_.finishTyping();
            }};
}

sketch::SketchChord SketchView::chipChord(const ScaleChip& chip) const
{
    return sketch::chordFromName(chip.chord, embeddedCatalogue(), processor_.guitarSetup());
}

void SketchView::playChips(const std::span<const ScaleChip> chips) const
{
    MidiClip clip{.name = {}, .chords = {}};
    for (const auto& chip : chips)
    {
        clip.chords.push_back(chipChord(chip).midiNotes);
    }
    processor_.audition(clip);
}

void SketchView::showImportProblem(const juce::String& message)
{
    importProblem_.show(editor_, message);
    importProblemTimeout_.startTimer(kImportProblemShownMs);
}

void SketchView::startImport()
{
    importProblem_.dismiss();
    editor_.finishTyping();
}

std::optional<ImportedSlots> SketchView::readImport(const juce::File& file, const std::size_t room)
{
    const auto contents = readMidiFile(file);
    if (!contents)
    {
        showImportProblem(contents.error());
        return std::nullopt;
    }
    auto imported = importedSlots(*contents, gridStepBeats(state_->chordRow.grid), room, embeddedCatalogue(),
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
    const auto imported = readImport(file, sketch::kMaxSlotsPerSection);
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
    const auto& open = sectionOpenIn(*processor_.sketch());
    if (sketch::isFull(open))
    {
        showImportProblem(kSectionFull);
        return;
    }
    const auto imported = readImport(file, sketch::freeSlots(open));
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
    const auto chord = std::exchange(draggedChord_, std::nullopt);
    if (!chord)
    {
        return;
    }
    const bool placed =
        editSection(drop.kind == DropKind::Fill ? kPickChordStep : kAddChordStep, [&](sketch::Section& section)
                    { return placeDroppedChord(section, drop, *chord, state_->songMeter); });
    if (placed)
    {
        editor_.selectAndShow(drop.index);
    }
}

ScalesPanel::Callbacks SketchView::scalesPanelCallbacks()
{
    return {.filtersChanged =
                [this](const theory::ScaleFilters& filters)
            {
                scaleFilters_ = filters;
                showScaleRows();
            },
            .picked = [this](const theory::Scale& scale) { pickScale(scale); },
            .auditioned = [this](const theory::Scale& scale) { auditionScale(scale); },
            .detect = [this](const DetectSource source)
            { detectScaleFrom(detectSections(source, processor_.openSection(), selectedSections_)); }};
}

void SketchView::showScaleRows()
{
    if (!state_)
    {
        return;
    }
    const auto& catalogue = embeddedCatalogue();
    rankedChords_ = sketch::chordsIn(*state_->sketch, state_->rankedBy);
    scalesPanel_.setModel(
        {.rows = scaleRows(sketch::materialOf(*state_->sketch, state_->rankedBy, catalogue), scaleFilters_, catalogue),
         .current = state_->scale,
         .rankedBy = rankedByLine(),
         .detect = detectChoicesNow()});
}

std::string SketchView::rankedByLine() const
{
    return rankedByText(sectionNames(*state_->sketch, state_->rankedBy));
}

DetectChoices SketchView::detectChoicesNow() const
{
    return detectChoices(*state_->sketch, state_->open, state_->selected);
}

void SketchView::detectScaleFrom(std::vector<sketch::SectionId> sections)
{
    editor_.finishTyping();
    const auto& catalogue = embeddedCatalogue();
    const auto scale = sketch::detectedScale(sketch::materialOf(*processor_.sketch(), sections, catalogue), catalogue);
    if (!scale)
    {
        return;
    }
    rankedBy_ = std::move(sections);
    rankedChords_.reset();
    setSongScale(kDetectScaleStep, *scale);
    // Detect re-ranks even when a picked scale keeps the list still.
    if (!rankedChords_)
    {
        showScaleRows();
    }
}

void SketchView::pickScale(const theory::Scale& scale)
{
    editor_.finishTyping();
    setSongScale(kChangeScaleStep, scale);
}

void SketchView::setSongScale(const std::string_view stepName, const theory::Scale& scale)
{
    processor_.editSketch(stepName, [&scale](sketch::Sketch& sketch) { sketch.scale = scale; });
    refresh();
}

void SketchView::auditionScale(const theory::Scale& scale) const
{
    processor_.audition(MidiClip{.name = {}, .chords = scaleRun(scale), .beatsPerChord = kBeatsPerScaleNote});
}

void SketchView::lookAndFeelChanged()
{
    resized();
}

void SketchView::resized()
{
    auto area = getLocalBounds();
    fretboard_.setBounds(area.removeFromTop(fretboard_.preferredHeight()));
    area.removeFromTop(Metrics::kGutter);
    scaleBar_.setBounds(area.removeFromTop(scaleBar_.preferredHeight()));
    area.removeFromTop(Metrics::kGutter);
    editor_.setBounds(area.removeFromTop(editor_.preferredHeight()));
    area.removeFromTop(Metrics::kGutter);
    bottomPanel_.setBounds(area);
    const auto popupSize = nextChordPopup_.preferredSize();
    nextChordPopup_.setBounds(area.getX(), area.getY(), std::min(popupSize.x, area.getWidth()),
                              std::min(popupSize.y, area.getHeight()));
}

} // namespace guitarcomposer::plugin
