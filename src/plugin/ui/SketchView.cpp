// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/SketchView.h"

#include "engine/sketch/Moods.h"
#include "engine/sketch/Repeat.h"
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

#include <array>
#include <optional>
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
constexpr std::string_view kRepeatStep = "Repeat chords";
constexpr std::string_view kMoveRepeatStep = "Move repeat";
constexpr std::string_view kRemoveRepeatStep = "Remove repeat";
constexpr std::int32_t kImportProblemDisplayMs = 6000;
constexpr std::int32_t kPlaybackChecksPerSecond = 30;

ChordRowModel chordRowModel(const std::optional<theory::Scale>& scale, const sketch::Section& section,
                            const theory::Meter& songMeter, const ChordNameSettings& chordNames, const GridStep grid)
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

std::string_view repeatStepFor(const sketch::RepeatAction action)
{
    switch (action)
    {
    case sketch::RepeatAction::Add:
        return kRepeatStep;
    case sketch::RepeatAction::Move:
        return kMoveRepeatStep;
    case sketch::RepeatAction::Remove:
        return kRemoveRepeatStep;
    }
    return kRepeatStep;
}

std::string_view scaleStepName(const LengthChange change)
{
    return change == LengthChange::Halve ? kHalveChordLengthsStep : kDoubleChordLengthsStep;
}

bool detectsSameScale(const sketch::Sketch& sketch, const sketch::Sketch& other)
{
    return sketch.scale == other.scale && sketch::chordsIn(sketch, {}) == sketch::chordsIn(other, {});
}

SectionTabsModel tabsModel(const sketch::Sketch& sketch, const sketch::SectionId current,
                           std::vector<sketch::SectionId> selected)
{
    SectionTabsModel model{.tabs = {}, .currentSection = current, .selectedSections = std::move(selected)};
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

template <typename Run, typename After> auto invokeThen(const Run& run, const After& after)
{
    if constexpr (std::is_void_v<std::invoke_result_t<const Run&>>)
    {
        run();
        after();
    }
    else
    {
        auto result = run();
        after();
        return result;
    }
}

void keepMovedSignsIn(sketch::Sketch& sketch, const sketch::SectionId id, const sketch::Section& before,
                      const theory::Meter& songMeter)
{
    if (const auto edited = sketch::indexOf(sketch, id))
    {
        sketch::alignMovedSignsToBarLines(sketch.sections[*edited], before, songMeter);
    }
}

} // namespace

template <typename Change>
auto SketchView::editSectionWithId(const std::string_view stepName, const sketch::SectionId id, Change&& change) const
{
    return processor_.editSketch(stepName,
                                 [this, id, &change](sketch::Sketch& sketch)
                                 {
                                     using Result = std::invoke_result_t<Change&, sketch::Sketch&, std::size_t>;
                                     const auto index = sketch::indexOf(sketch, id);
                                     if (!index)
                                     {
                                         return Result();
                                     }
                                     const auto before = sketch.sections[*index];
                                     return invokeThen([&] { return change(sketch, *index); }, [&]
                                                       { keepMovedSignsIn(sketch, id, before, state_->songMeter); });
                                 });
}

template <typename Change> auto SketchView::editSection(const std::string_view stepName, Change&& change)
{
    const auto changeCurrent = [&change](sketch::Sketch& sketch, const std::size_t index)
    { return change(sketch.sections[index]); };
    return invokeThen([&] { return editSectionWithId(stepName, processor_.currentSectionId(), changeCurrent); },
                      [this] { refresh(); });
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
          [this](const bool open) { chordIdeas_.setPopupOpen(open); },
          [this](const std::vector<std::size_t>& selected) { pressRepeat(selected); }),
      scaleChoices_(processor, scaleChoicesCallbacks()), importer_(processor, editor_, importerCallbacks())
{
    addAndMakeVisible(scaleChoices_.panel());
    addAndMakeVisible(chordIdeas_.scaleBar());
    addAndMakeVisible(editor_);
    addAndMakeVisible(fretboard_);
    addChildComponent(chordIdeas_.popup());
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
                [this](const std::size_t index)
            {
                return editSection(kAddRestStep, [this, index](sketch::Section& section)
                                   { return sketch::insertNoChord(section, index, state_->songMeter); });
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
            .lengthsChanged =
                [this](const std::vector<std::size_t>& slots, const LengthChange change)
            {
                editSection(scaleStepName(change), [&slots, change](sketch::Section& section)
                            { sketch::multiplySlotLengths(section, slots, factorOf(change)); });
            },
            .typed = [this](const std::size_t index, const std::string& typed, const std::string& opened)
            { return commitTypedChord(index, typed, opened); },
            .checked = [this](const std::size_t index, const std::string& typed, const std::string& opened)
            { return problemWith(index, typed, opened); },
            .moved = [this](const std::size_t from, const RowDrop drop)
            { return dropDragged(kMoveChordStep, std::array{from}, drop, false); },
            .copied = [this](const std::size_t from, const RowDrop drop)
            { return dropDragged(kCopyChordStep, std::array{from}, drop, true); },
            .movedMultiple = [this](const std::vector<std::size_t>& from, const RowDrop drop)
            { return dropDragged(kMoveChordsStep, from, drop, false); },
            .copiedMultiple = [this](const std::vector<std::size_t>& from, const RowDrop drop)
            { return dropDragged(kCopyChordsStep, from, drop, true); },
            .resizeStarted =
                [this]
            {
                processor_.beginSketchTransaction(kResizeChordStep);
                resizedFrom_ = currentSectionIn(*state_->sketch);
            },
            .resizedTo =
                [this](const std::size_t slot, const double lengthBeats, const double gridStepBeats)
            {
                resizeFromStart([slot, lengthBeats, gridStepBeats](sketch::Section& section)
                                { sketch::resizeSlot(section, slot, lengthBeats, gridStepBeats); });
            },
            .startMovedTo =
                [this](const std::size_t slot, const double startBeats, const double gridStepBeats)
            {
                resizeFromStart([slot, startBeats, gridStepBeats](sketch::Section& section)
                                { sketch::moveSlotStart(section, slot, startBeats, gridStepBeats); });
            },
            .resizeEnded =
                [this]
            {
                processor_.endSketchTransaction();
                resizedFrom_.reset();
            },
            .selected = [this](const std::optional<std::size_t> slot) { select(slot); },
            .selectionChanged = {},
            .chipDropped = [this](const RowDrop drop) { dropChip(drop); },
            .fileDropped = [this](const juce::File& file, const RowDrop drop) { importer_.importIntoRow(file, drop); }};
}

SectionTabs::Callbacks SketchView::tabCallbacks()
{
    return {.opened = [this](const sketch::SectionId id) { openSection(id); },
            .selectionToggled =
                [this](const sketch::SectionId id)
            {
                selectedSections_ = toggledSelection(selectedSections_, id, processor_.currentSectionId());
                refresh();
            },
            .detectAsked = [this](const sketch::SectionId id) { scaleChoices_.detectFrom({id}); },
            .added = [this] { addSection(); },
            .renamed = [this](const sketch::SectionId id, const std::string& name) { renameSection(id, name); },
            .duplicated = [this](const sketch::SectionId id) { duplicateSection(id); },
            .clearAsked = [this](const sketch::SectionId id) { askToClear(id); },
            .deleteAsked = [this](const sketch::SectionId id) { askToDelete(id); },
            .fileDropped = [this](const juce::File& file) { importer_.importAsSection(file); }};
}

SectionDragButton::Callbacks SketchView::sectionDragCallbacks() const
{
    return {.clip = [this] { return sectionClip(currentSectionIn(*state_->sketch), state_->songMeter); },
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

MidiImporter::Callbacks SketchView::importerCallbacks()
{
    return {.importStarted =
                [this]
            {
                importProblem_.dismiss();
                editor_.finishTyping();
            },
            .problemFound = [this](const juce::String& message) { showImportProblem(message); },
            .freeSlotsInOpenSection = [this] { return sketch::freeSlotCount(currentSectionIn(*processor_.sketch())); },
            .sectionImported =
                [this](const sketch::Section& section, const std::size_t leftOut)
            {
                addAndOpen(kImportMidiStep,
                           [&section](sketch::Sketch& sketch) { return sketch::addSection(sketch, section); });
                reportLeftOut(leftOut);
            },
            .chordsImported =
                [this](const RowDrop drop, const std::vector<sketch::ChordSlot>& slots, const std::size_t leftOut)
            {
                editSection(kImportMidiStep, [&](sketch::Section& section)
                            { return sketch::insertSlots(section, drop.index, slots, drop.segmentSource); });
                reportLeftOut(leftOut);
            }};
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
    editor_.showPlayhead(sketch::writtenBeatAt(currentSectionIn(*state_->sketch), state_->songMeter, *beat));
}

// Each step starts again from the section before the drag, so the rests that keep a repeat on its bar lines
// don't pile up while the mouse moves.
void SketchView::resizeFromStart(const std::function<void(sketch::Section&)>& resize)
{
    if (!resizedFrom_)
    {
        return;
    }
    editSection(kResizeChordStep,
                [&](sketch::Section& section)
                {
                    section = *resizedFrom_;
                    resize(section);
                });
}

void SketchView::pressRepeat(const std::vector<std::size_t>& selected)
{
    editSection(repeatStepFor(sketch::repeatActionFor(currentSectionIn(*state_->sketch), selected)),
                [&](sketch::Section& section) { sketch::applyRepeatAction(section, state_->songMeter, selected); });
}

RoleAndMoodCallbacks SketchView::labelCallbacks()
{
    return {.roleChosen = [this](const std::optional<sketch::SectionRole> role)
            { editSection(kChangeRoleStep, [role](sketch::Section& section) { section.role = role; }); },
            .mood = {.opened = [this] { processor_.beginSketchTransaction(kChangeMoodStep); },
                     .toggled =
                         [this](const std::string& word)
                     {
                         editSection(kChangeMoodStep, [&word](sketch::Section& section)
                                     { section.moods = sketch::toggledMoods(section.moods, word); });
                     },
                     .closed =
                         [this]
                     {
                         processor_.endSketchTransaction();
                         refresh();
                     }}};
}

const sketch::Section& SketchView::currentSectionIn(const sketch::Sketch& sketch) const
{
    return sketch.sections[sketch::indexOf(sketch, processor_.currentSectionId()).value_or(0)];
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
    const auto& slots = currentSectionIn(sketch).slots;
    std::optional<theory::Chord> displayedName;
    if (index < slots.size() && slots[index].chord)
    {
        displayedName =
            sketch::displayedName(*slots[index].chord, state_->scale, embeddedCatalogue(), processor_.displayOptions());
    }

    const auto outcome = readTyping(typed, opened, displayedName);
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

std::optional<std::string> SketchView::commitTypedChord(const std::size_t index, const std::string& typed,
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
        const auto step = index < currentSectionIn(*sketch).slots.size() ? kTypeChordStep : kAddRestStep;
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
    if (const auto& slots = currentSectionIn(*sketch).slots; slot < slots.size() && slots[slot].chord)
    {
        processor_.audition(MidiClip{.name = {}, .chords = {slots[slot].chord->midiNotes}});
    }
}

void SketchView::undo()
{
    undoOrRedo([this] { processor_.undo(); });
}

void SketchView::redo()
{
    undoOrRedo([this] { processor_.redo(); });
}

void SketchView::undoOrRedo(const std::function<void()>& step)
{
    // Undoing mid-drag would change the chips and the chord row under the pointer.
    if (isDragAndDropActiveIn(*this))
    {
        return;
    }
    editor_.finishTyping();
    step();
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
    if (state_ && (state.sketch != state_->sketch || state.currentSection != state_->currentSection))
    {
        importer_.dismissQuestion();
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
                                   .currentSection = {},
                                   .selectedSections = {},
                                   .scaleChordType = {},
                                   .scaleRankingSections = {},
                                   .songMeter = {}};
        });
    state.profile = processor_.profileWith(state.hand);
    state.sketch = processor_.sketch();
    state.currentSection = processor_.currentSectionId();
    state.scale = songScaleOf(*state.sketch);
    state.scaleChordType = processor_.scaleChordType();
    state.scaleRankingSections = processor_.scaleRankingSections();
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
    selectedSlot_ = slot;
    if (state_)
    {
        chordIdeas_.showSelected(selectedSlot(*state_));
        showSelectedChord();
    }
}

void SketchView::editNotesAt(const FretClick& click)
{
    editor_.finishTyping();
    if (!selectedSlot_ || !state_)
    {
        return;
    }
    const auto slot = *selectedSlot_;
    const auto fretboard = fretboardProfile(*state_);
    editSection(kChangeChordNotesStep,
                [&](sketch::Section& section)
                {
                    if (slot < section.slots.size())
                    {
                        auto& chord = section.slots[slot].chord;
                        chord = sketch::editedAt(chord, {.string = click.string, .fret = click.fret}, fretboard,
                                                 embeddedCatalogue());
                    }
                });
    audition(slot);
}

guitar::Profile SketchView::fretboardProfile(const SketchViewState& state)
{
    auto fretboard = state.profile;
    fretboard.highestFret = state.fretboard.frets;
    return fretboard;
}

const sketch::ChordSlot* SketchView::selectedSlot(const SketchViewState& state) const
{
    const auto& slots = currentSectionIn(*state.sketch).slots;
    return selectedSlot_ && *selectedSlot_ < slots.size() ? &slots[*selectedSlot_] : nullptr;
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
    const auto shape = sketch::displayedShape(*slot->chord, fretboardProfile(state));
    return SelectedChord{.midiNotes = slot->chord->midiNotes,
                         .shape = shape ? std::optional(*shape) : std::nullopt,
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
    if (!model.selected || !model.selected->shape)
    {
        scrolledSlot_.reset();
        return;
    }
    if (const ScrolledSlot slot{.section = state_->currentSection, .slot = selectedSlot_}; slot != scrolledSlot_)
    {
        fretboard_.scrollToShow(*model.selected->shape);
        scrolledSlot_ = slot;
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
    editor_.setModel(tabsModel(*state_->sketch, state_->currentSection, state_->selectedSections),
                     chordRowModel(state_->scale, currentSectionIn(*state_->sketch), state_->songMeter,
                                   state_->chordNames, state_->chordRow.grid));
    chordIdeas_.show(*state_, selectedSlot(*state_));
    scaleChoices_.show(*state_);
    showSelectedChord();
    resized();
}

void SketchView::keepSectionChoices(SketchViewState& state)
{
    selectedSections_ = stillSelected(selectedSections_, *state.sketch, state.currentSection);
    state.selectedSections = selectedSections_;
}

void SketchView::showImportProblem(const juce::String& message)
{
    importProblem_.showWithoutArrow(editor_, message);
    importProblemTimeout_.startTimer(kImportProblemDisplayMs);
}

void SketchView::reportLeftOut(const std::size_t leftOut)
{
    if (leftOut > 0)
    {
        showImportProblem(leftOutMessage(leftOut));
    }
}

std::optional<std::size_t> SketchView::dropDragged(const std::string_view stepName,
                                                   const std::span<const std::size_t> dragged, const RowDrop drop,
                                                   const bool copying)
{
    const auto result = editSection(stepName, [&](sketch::Section& section)
                                    { return placeDragged(section, dragged, drop, copying, state_->songMeter); });
    return result ? std::optional(result->first) : std::nullopt;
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
    const auto fullWidth = [&content](const VerticalSpan band)
    { return content.withY(band.top).withHeight(band.height); };
    scaleChoices_.panel().setBounds(fullWidth(layout.scalesPanel));
    scaleBar.setBounds(fullWidth(layout.scaleBar));
    editor_.setBounds(fullWidth(layout.section));
    fretboard_.setBounds(fullWidth(layout.neck));
    popup.setBounds(fullWidth(layout.chordIdeas));
}

} // namespace guitarcomposer::plugin
