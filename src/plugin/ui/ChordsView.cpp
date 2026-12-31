// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/ChordsView.h"

#include "engine/progression/Slots.h"
#include "engine/progression/Unroll.h"
#include "engine/session/Moods.h"
#include "engine/session/SongScale.h"
#include "plugin/EmbeddedData.h"
#include "plugin/chords/ChordPlacement.h"
#include "plugin/chords/ChordText.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/MidiImport.h"
#include "plugin/midi/SectionClip.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/ui/ChordsViewLayout.h"
#include "plugin/ui/ContentArea.h"
#include "plugin/ui/Theme.h"

#include <cstdint>
#include <format>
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
constexpr std::string_view kResizeChordsStep = "Resize chords";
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
constexpr std::string_view kAddChordsStep = "Add chords";
constexpr std::string_view kImportMidiStep = "Import MIDI";
constexpr std::string_view kRepeatStep = "Repeat chords";
constexpr std::string_view kRemoveRepeatStep = "Remove repeat";
constexpr std::string_view kChangeRepeatCountStep = "Change repeat count";
constexpr std::string_view kMoveRepeatSignStep = "Move repeat sign";
constexpr std::string_view kAddEndingsStep = "Add endings";
constexpr std::string_view kRemoveEndingsStep = "Remove endings";
constexpr std::int32_t kProblemDisplayMs = 6000;
constexpr std::int32_t kPlaybackChecksPerSecond = 30;

juce::String sectionPastMaxLengthMessage()
{
    return std::format("This section is longer than {} bars, so no more chords can be added.",
                       progression::kMaxBarsPerSection);
}

ChordRowModel chordRowModel(const std::optional<theory::Scale>& scale, const session::Section& section,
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

FretboardChord fretboardChordOf(const progression::Chord& chord, const guitar::Profile& fretboard)
{
    const auto shape = progression::displayedShape(chord, fretboard);
    return FretboardChord{.midiNotes = chord.midiNotes,
                          .shape = shape ? std::optional(*shape) : std::nullopt,
                          .problem = shape ? std::nullopt : std::optional(shape.error())};
}

std::string_view deleteStepName(const std::size_t slotCount)
{
    return slotCount == 1 ? kDeleteChordStep : kDeleteChordsStep;
}

std::string_view moveStepName(const std::size_t slotCount)
{
    return slotCount == 1 ? kMoveChordStep : kMoveChordsStep;
}

std::string_view copyStepName(const std::size_t slotCount)
{
    return slotCount == 1 ? kCopyChordStep : kCopyChordsStep;
}

std::optional<progression::SlotRange> insertedSlotsOf(const progression::SlotChanges& changes)
{
    return changes.insertedSlots.count > 0 ? std::optional(changes.insertedSlots) : std::nullopt;
}

std::string_view resizeStepName(const std::size_t resizedSlotCount)
{
    return resizedSlotCount == 1 ? kResizeChordStep : kResizeChordsStep;
}

std::string_view dropStepName(const RowDrop drop, const std::size_t chordCount)
{
    if (chordCount > 1)
    {
        return kAddChordsStep;
    }
    return drop.kind == DropKind::Replace ? kPickChordStep : kAddChordStep;
}

std::string_view lengthChangeStepName(const LengthChange change)
{
    return change == LengthChange::Halve ? kHalveChordLengthsStep : kDoubleChordLengthsStep;
}

bool detectsSameScale(const session::Session& session, const session::Session& other)
{
    return session.scale == other.scale && session::chordsIn(session, {}) == session::chordsIn(other, {});
}

SectionTabsModel tabsModel(const session::Session& session, const session::SectionId current,
                           std::vector<session::SectionId> selected)
{
    SectionTabsModel model{.tabs = {}, .currentSection = current, .selectedSections = std::move(selected)};
    for (const auto& section : session.sections)
    {
        model.tabs.push_back({.id = section.id,
                              .name = section.name,
                              .role = section.role,
                              .cleared = session::isCleared(section),
                              .hasChords = session::hasChords(section)});
    }
    return model;
}

} // namespace

template <typename Change>
auto ChordsView::editSectionWithId(const std::string_view stepName, const session::SectionId id, Change&& change) const
{
    return processor_.store().editSession(stepName,
                                          [id, &change](session::Session& session)
                                          {
                                              using Result =
                                                  std::invoke_result_t<Change&, session::Session&, std::size_t>;
                                              const auto index = session::indexOf(session, id);
                                              return index ? change(session, *index) : Result();
                                          });
}

template <typename Change> auto ChordsView::editSection(const std::string_view stepName, Change&& change) const
{
    return editSectionWithId(stepName, state_->currentSection,
                             [&change](session::Session& session, const std::size_t index)
                             { return change(session.sections[index]); });
}

bool ChordsView::applySectionEdit(const std::string_view stepName, const progression::SectionEdit& edit) const
{
    return editSection(stepName,
                       [this, &edit](session::Section& section)
                       {
                           return progression::applyEditInPlace(section, edit, state_->songMeter) ==
                                  progression::EditOutcome::Changed;
                       });
}

progression::SlotChanges
ChordsView::applySectionEditAndSelect(const std::string_view stepName, const progression::SectionEdit& edit,
                                      const FindSlotsToSelectAfterEdit& findSlotsToSelectAfterEdit)
{
    progression::SlotChanges changes;
    changeAndSelect(
        [&]
        {
            editSection(stepName,
                        [&](session::Section& section)
                        {
                            auto result = progression::applyEdit(section, edit, state_->songMeter);
                            section = std::move(result.section);
                            changes = result.changes;
                        });
        },
        [&] { return findSlotsToSelectAfterEdit(changes); });
    return changes;
}

void ChordsView::changeAndSelect(const std::function<void()>& change, FindSlotsToSelect findSlotsToSelect)
{
    findSlotsToSelectOnRefresh_ = std::move(findSlotsToSelect);
    change();
    if (findSlotsToSelectOnRefresh_)
    {
        refresh();
    }
}

void ChordsView::startPendingEdit(const std::string_view stepName)
{
    pendingEdit_.emplace(processor_.store(), stepName, session::PendingEditKind::KeptAtEnd);
}

void ChordsView::applySectionEditInPendingEdit(const progression::SectionEdit& edit)
{
    pendingEdit_->change([this, &edit](session::Section& section)
                         { progression::applyEditInPlace(section, edit, state_->songMeter); });
}

ChordsView::ChordsView(GuitarComposerProcessor& processor)
    : processor_(processor),
      fretboard_(embeddedTunings(),
                 {.onTuningChange =
                      [this](const guitar::Tuning& tuning)
                  {
                      processor_.store().changeSettings(
                          [&tuning](ProjectSettings& settings)
                          { settings.instrument = settings.instrument.withTuning(tuning); });
                  },
                  .onCapoChange =
                      [this](const std::int32_t capo)
                  {
                      processor_.store().changeSettings([capo](ProjectSettings& settings)
                                                        { settings.instrument = settings.instrument.withCapo(capo); });
                  },
                  .onNoteClick = [this](const FretClick& click)
                  { processor_.playback().audition(MidiClip{.name = {}, .chords = {{click.midi}}}); },
                  .onNoteEdit = [this](const FretClick& click) { editNotesAt(click); }}),
      chordIdeas_(processor, chordIdeasCallbacks()),
      editor_(
          tabCallbacks(), chordRowCallbacks(), roleAndMoodCallbacks(), sectionDragCallbacks(), playbackCallbacks(),
          [this](const GridStep grid)
          { processor_.userSettings().update([grid](UserSettings& settings) { settings.chordRow.grid = grid; }); },
          [this](const bool open) { chordIdeas_.setPopupOpen(open); },
          [this](const std::vector<std::size_t>& selected) { pressRepeat(selected); }),
      scaleChoices_(processor, scaleChoicesCallbacks()), recordingEditor_(processor, recordingEditorCallbacks()),
      chordEditor_(processor, chordEditorCallbacks()), importer_(processor, editor_, importerCallbacks())
{
    addAndMakeVisible(scaleChoices_.panel());
    addChildComponent(recordingEditor_.panel());
    addAndMakeVisible(chordIdeas_.scaleBar());
    addAndMakeVisible(editor_);
    addAndMakeVisible(fretboard_);
    addChildComponent(chordEditor_.panel());
    addChildComponent(chordIdeas_.popup());
    processor_.addChangeListener(this);
    refresh();
    playbackCheck_.startTimerHz(kPlaybackChecksPerSecond);
}

ChordsView::~ChordsView()
{
    processor_.removeChangeListener(this);
    processor_.stopRecording();
}

ChordRow::Callbacks ChordsView::chordRowCallbacks()
{
    return {
        .onAudition = [this](const std::size_t slot) { audition(slot); },
        .onAddRest =
            [this](const RowDrop drop)
        {
            return applySectionEdit(kAddRestStep,
                                    progression::InsertBar{.index = drop.index, .segmentSource = drop.segmentSource});
        },
        .onDelete =
            [this](const std::vector<std::size_t>& slots)
        {
            chordEditor_.close();
            applySectionEdit(deleteStepName(slots.size()), progression::DeleteSlots{.indices = slots});
        },
        .onCut =
            [this](const std::vector<std::size_t>& slots)
        {
            chordEditor_.close();
            applySectionEdit(kCutChordsStep, progression::CutSlots{.indices = slots});
        },
        .onPaste =
            [this](const std::optional<std::size_t> lastSelected, const std::vector<progression::ChordSlot>& slots)
        {
            const auto target = progression::pastePoint(currentSectionIn(*state_), lastSelected);
            return addSlotsAndSelect(kPasteChordsStep, progression::InsertSlots{.slots = slots, .target = target},
                                     leftOutMessage);
        },
        .onLengthsChange = [this](const LengthChange change, const progression::MultiplySlotLengths& edit)
        { applySectionEdit(lengthChangeStepName(change), edit); },
        .onCommit = [this](const std::size_t index, const std::string& typed, const std::string& opened)
        { return commitTypedChord(index, typed, opened); },
        .checked = [this](const std::size_t index, const std::string& typed, const std::string& opened)
        { return problemWith(index, typed, opened); },
        .onMove = [this](const std::vector<std::size_t>& dragged, const RowDrop drop)
        { dropDraggedSlots(moveStepName(dragged.size()), dragged, drop, false); },
        .onCopy = [this](const std::vector<std::size_t>& dragged, const RowDrop drop)
        { dropDraggedSlots(copyStepName(dragged.size()), dragged, drop, true); },
        .onResizeStart = [this](const std::size_t resizedSlotCount)
        { startPendingEdit(resizeStepName(resizedSlotCount)); },
        .onResize = [this](const progression::SectionEdit& edit) { resizeSlots(edit); },
        .onResizeEnd = [this] { pendingEdit_.reset(); },
        .onResizeCancel = [this] { cancelResize(); },
        .onSelect = [this](const std::optional<std::size_t> slot) { select(slot); },
        .onSelectionChange =
            [this]
        {
            if (editor_.hasSelection())
            {
                recordingEditor_.panel().clearSelection();
            }
        },
        .onHoveredChordChange = [this] { updateFretboard(); },
        .onSelectionRectangleChange = {},
        .isRepeatEnabled = {},
        .onRepeatClick = {},
        .onEndingsClick = [this](const std::size_t firstSelected) { pressEndings(firstSelected); },
        .onChordsDrop = [this](const RowDrop drop, const std::span<const DraggedChord> chords)
        { return dropDraggedChords(drop, chords); },
        .onFileDrop = [this](const juce::File& file, const RowDrop drop) { importer_.importIntoRow(file, drop); },
        .repeatCount = {.onOpen =
                            [this]
                        {
                            // Adding a repeat opens this popup too, and its count is part of the same step.
                            if (!pendingEdit_)
                            {
                                startPendingEdit(kChangeRepeatCountStep);
                            }
                        },
                        .onPassCountChange = [this](const std::int32_t passCount)
                        { applySectionEditInPendingEdit(progression::SetPassCount{passCount}); },
                        .onClose = [this] { pendingEdit_.reset(); }},
        .onSignMove = [this](const SignPosition target)
        { applySectionEdit(kMoveRepeatSignStep, signMoveEdit(target)); },
        .onEditChordRequest = [this](const std::size_t slot) { openChordEditor(slot); },
    };
}

ChordEditor::Callbacks ChordsView::chordEditorCallbacks()
{
    return {.onEditStart = [this] { editor_.finishTyping(); },
            .onAudition = [this](const std::size_t slot) { audition(slot); },
            .onOpenChange =
                [this](const bool open)
            {
                setWorkAreaVisible(!open);
                chordIdeas_.scaleBar().setVisible(!open);
                editor_.setEditingChord(open);
            },
            .variantCards = chordIdeas_.cardCallbacks()};
}

void ChordsView::openChordEditor(const std::size_t slot)
{
    editor_.finishTyping();
    chordIdeas_.setPopupOpen(false);
    editor_.selectAndScrollTo(slot);
    processor_.stopRecording();
    chordEditor_.open();
    updateChordEditor();
}

void ChordsView::updateChordEditor()
{
    chordEditor_.setState(*state_, selectedSlot_, selectedSlot(*state_));
}

void ChordsView::pressEndings(const std::size_t firstSelected)
{
    if (session::hasEndings(currentSectionIn(*state_)))
    {
        applySectionEdit(kRemoveEndingsStep, progression::RemoveEndings{});
        return;
    }
    applySectionEdit(kAddEndingsStep, progression::AddEndings{firstSelected});
}

SectionTabs::Callbacks ChordsView::tabCallbacks()
{
    return {.onOpen = [this](const session::SectionId id) { openSection(id); },
            .onSelectionToggle =
                [this](const session::SectionId id)
            {
                selectedSections_ = toggledSelection(selectedSections_, id, state_->currentSection);
                refresh();
            },
            .onDetectRequest = [this](const session::SectionId id) { scaleChoices_.detectFromSections({id}); },
            .onAdd = [this] { addSection(); },
            .onRename = [this](const session::SectionId id, const std::string& name) { renameSection(id, name); },
            .onDuplicate = [this](const session::SectionId id) { duplicateSection(id); },
            .onClearRequest = [this](const session::SectionId id) { askToClear(id); },
            .onDeleteRequest = [this](const session::SectionId id) { askToDelete(id); },
            .onFileDrop = [this](const juce::File& file) { importer_.importAsSection(file); }};
}

SectionDragButton::Callbacks ChordsView::sectionDragCallbacks() const
{
    return {.clip = [this] { return sectionClip(currentSectionIn(*state_), state_->songMeter); },
            .bpm = [this] { return processor_.playback().tempo(); }};
}

PlaybackButtons::Callbacks ChordsView::playbackCallbacks() const
{
    return {.onPlay = [this] { processor_.playback().playSection(); },
            .onStop = [this] { processor_.playback().stopSection(); },
            .onLoopChange =
                [this](const bool loop)
            {
                processor_.store().changeSettings([loop](ProjectSettings& settings)
                                                  { settings.playbackSettings.loopSection = loop; });
            }};
}

ChordIdeas::Callbacks ChordsView::chordIdeasCallbacks()
{
    return {.onEditStart = [this] { editor_.finishTyping(); },
            .onScaleNameClick = [this] { scaleChoices_.panel().scrollToCurrentScale(); },
            .onPopupOpenChange = [this](const bool open) { editor_.setIdeasOpen(open); },
            .onHoveredChordChange = [this] { updateFretboard(); }};
}

MidiImporter::Callbacks ChordsView::importerCallbacks()
{
    return {.onImportStart =
                [this]
            {
                problemPopup_.dismiss();
                editor_.finishTyping();
            },
            .onProblem = [this](const juce::String& message) { showProblem(message); },
            .isCurrentSectionFull = [this]
            { return progression::isFull(currentSectionIn(*state_), state_->songMeter); },
            .onSectionImport =
                [this](const session::Section& section, const progression::SlotChanges& changes)
            {
                addAndOpen(kImportMidiStep,
                           [&section](session::Session& session) { return session::addSection(session, section); });
                reportLeftOut(changes, leftOutMessage);
            },
            .onChordsImport =
                [this](const progression::InsertSlots& edit)
            {
                const auto changes = applySectionEditAndSelect(
                    kImportMidiStep, edit, [this](const progression::SlotChanges& imported)
                    { return chordEditor_.isOpen() ? slotsToSelectAfterAdding(imported) : std::nullopt; });
                reportLeftOut(changes, leftOutMessage);
            }};
}

ScaleChoices::Callbacks ChordsView::scaleChoicesCallbacks()
{
    return {.onEditStart = [this] { editor_.finishTyping(); },
            .onPanelChange = [this](const WorkAreaPanel panel) { openPanel(panel); }};
}

RecordingEditor::Callbacks ChordsView::recordingEditorCallbacks()
{
    return {.onPanelChange = [this](const WorkAreaPanel panel) { openPanel(panel); },
            .onSelect = [this] { editor_.clearSelection(); },
            .onHoveredChordChange =
                [this]
            {
                if (state_)
                {
                    updateFretboard();
                }
            },
            .onDetectScale = [this](std::vector<progression::Chord> chords)
            { scaleChoices_.detectFromRecordedChords(std::move(chords)); }};
}

void ChordsView::openPanel(const WorkAreaPanel panel)
{
    if (panel == workAreaPanel_)
    {
        return;
    }
    workAreaPanel_ = panel;
    if (panel != WorkAreaPanel::Record)
    {
        processor_.stopRecording();
    }
    setWorkAreaVisible(true);
}

void ChordsView::setWorkAreaVisible(const bool visible)
{
    scaleChoices_.panel().setVisible(visible && workAreaPanel_ == WorkAreaPanel::Scales);
    recordingEditor_.panel().setVisible(visible && workAreaPanel_ == WorkAreaPanel::Record);
}

void ChordsView::showPlayback()
{
    editor_.setPlaying(processor_.playback().sectionPlaying());
    scaleChoices_.checkAuditionEnded();
    chordIdeas_.checkAuditionEnded();
    const auto beat = processor_.playback().sectionPlayingBeat();
    if (!beat || !state_)
    {
        editor_.setPlayhead(std::nullopt);
        return;
    }
    editor_.setPlayhead(progression::writtenBeatAt(currentSectionIn(*state_), *beat));
}

void ChordsView::resizeSlots(const progression::SectionEdit& edit)
{
    const auto sectionBeforeResize = processor_.store().read(committedCurrentSectionIn);
    pendingEdit_->change([&](session::Section& section)
                         { progression::applyResize(section, sectionBeforeResize, edit, state_->songMeter); });
}

void ChordsView::cancelResize()
{
    const auto sectionBeforeResize = processor_.store().read(committedCurrentSectionIn);
    pendingEdit_->change([&sectionBeforeResize](session::Section& section)
                         { progression::copySlotLengths(sectionBeforeResize, section); });
    pendingEdit_.reset();
}

void ChordsView::pressRepeat(const std::vector<std::size_t>& selected)
{
    if (currentSectionIn(*state_).repeat)
    {
        applySectionEdit(kRemoveRepeatStep, progression::RemoveRepeat{});
        return;
    }
    startPendingEdit(kRepeatStep);
    applySectionEditInPendingEdit(progression::AddRepeat{.indices = selected});
    if (!editor_.openRepeatCount())
    {
        pendingEdit_.reset();
    }
}

RoleAndMoodCallbacks ChordsView::roleAndMoodCallbacks()
{
    return {.onRoleChange = [this](const std::optional<session::SectionRole> role)
            { editSection(kChangeRoleStep, [role](session::Section& section) { section.role = role; }); },
            .mood = {.onOpen = [this] { startPendingEdit(kChangeMoodStep); },
                     .onToggle =
                         [this](const std::string& word)
                     {
                         pendingEdit_->change([&word](session::Section& section)
                                              { section.moods = session::toggledMoods(section.moods, word); });
                     },
                     .onClose = [this] { pendingEdit_.reset(); }}};
}

void ChordsView::openSection(const session::SectionId id)
{
    // On a touch screen, another finger can press a tab during a resize.
    if (pendingEdit_ && pendingEdit_->isPending())
    {
        return;
    }
    editor_.finishTyping();
    if (id == state_->currentSection)
    {
        selectedSections_ = {id};
        refresh();
        return;
    }
    chordEditor_.close();
    selectedSections_ = {id};
    processor_.store().openSection(id);
}

void ChordsView::addAndOpen(const std::string_view stepName,
                            const std::function<std::optional<std::size_t>(session::Session&)>& add)
{
    editor_.finishTyping();
    // An edit runs twice while a shape is tried, which would give the new section two ids.
    chordEditor_.close();
    const auto added =
        processor_.store().editSession(stepName,
                                       [&add](session::Session& session) -> std::optional<session::SectionId>
                                       {
                                           const auto index = add(session);
                                           return index ? std::optional(session.sections[*index].id) : std::nullopt;
                                       });
    if (added)
    {
        openSection(*added);
    }
}

void ChordsView::addSection()
{
    addAndOpen(kAddSectionStep, [](session::Session& session) { return session::addSection(session); });
}

void ChordsView::renameSection(const session::SectionId id, const std::string& name)
{
    editSectionWithId(kRenameSectionStep, id, [&name](session::Session& session, const std::size_t index)
                      { session::renameSection(session.sections[index], name); });
}

void ChordsView::duplicateSection(const session::SectionId id)
{
    addAndOpen(kDuplicateSectionStep,
               [id](session::Session& session)
               {
                   const auto index = session::indexOf(session, id);
                   return index ? session::duplicateSection(session, *index) : std::nullopt;
               });
}

const session::Section* ChordsView::sectionWithId(const session::SectionId id) const
{
    const auto& session = *state_->session;
    const auto index = session::indexOf(session, id);
    return index ? &session.sections[*index] : nullptr;
}

void ChordsView::confirmFor(const session::SectionId id, Confirmation confirmation, std::function<void()> act)
{
    confirming_ = id;
    confirm_.show(*this, std::move(confirmation), std::move(act));
}

void ChordsView::askToClear(const session::SectionId id)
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
                   editSectionWithId(kClearSectionStep, id, [](session::Session& session, const std::size_t index)
                                     { session::clearSection(session.sections[index]); });
               });
}

void ChordsView::askToDelete(const session::SectionId id)
{
    const auto* section = sectionWithId(id);
    if (section == nullptr)
    {
        return;
    }
    if (session::isCleared(*section))
    {
        deleteSection(id);
        return;
    }
    const auto message = "Delete " + juce::String(section->name) + "? Its chords, role and moods go with it.";
    confirmFor(id, {.message = message, .action = "Delete"}, [this, id] { deleteSection(id); });
}

void ChordsView::deleteSection(const session::SectionId id)
{
    editor_.finishTyping();
    editSectionWithId(kDeleteSectionStep, id, [](session::Session& session, const std::size_t index)
                      { return session::deleteSection(session, index); });
}

ChordsView::CheckedEntry ChordsView::checkEntry(const std::size_t index, const std::string& typed,
                                                const std::string& opened) const
{
    const auto& slots = currentSectionIn(*state_).slots;
    std::optional<theory::Chord> displayedName;
    if (index < slots.size() && slots[index].chord)
    {
        displayedName = progression::displayedName(*slots[index].chord, state_->scale, embeddedCatalogue(),
                                                   processor_.displayOptions());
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
        auto chord = progression::chordFromName(name->chord, embeddedCatalogue(), processor_.guitarSetup());
        if (!progression::hasPlayableNotes(chord))
        {
            return TypingProblem{std::string(kTooManyNotesMessage)};
        }
        return chord;
    }
    return TypedUnchanged{};
}

std::optional<std::string> ChordsView::problemIn(const CheckedEntry& entry)
{
    if (const auto* problem = std::get_if<TypingProblem>(&entry))
    {
        return problem->message;
    }
    return std::nullopt;
}

std::optional<std::string> ChordsView::problemWith(const std::size_t index, const std::string& typed,
                                                   const std::string& opened) const
{
    return problemIn(checkEntry(index, typed, opened));
}

std::optional<std::string> ChordsView::commitTypedChord(const std::size_t index, const std::string& typed,
                                                        const std::string& opened)
{
    const auto& section = currentSectionIn(*state_);
    const auto entry = checkEntry(index, typed, opened);
    if (auto problem = problemIn(entry))
    {
        return problem;
    }
    if (std::holds_alternative<TypedRest>(entry))
    {
        const auto step = index < section.slots.size() ? kTypeChordStep : kAddRestStep;
        applySectionEdit(step, editFromTyping(section, index, std::nullopt));
    }
    else if (const auto* chord = std::get_if<progression::Chord>(&entry))
    {
        applySectionEdit(kTypeChordStep, editFromTyping(section, index, *chord));
    }
    return std::nullopt;
}

void ChordsView::audition(const std::size_t slot) const
{
    if (const auto& slots = currentSectionIn(*state_).slots; slot < slots.size() && slots[slot].chord)
    {
        processor_.playback().audition(MidiClip{.name = {}, .chords = {slots[slot].chord->midiNotes}});
    }
}

void ChordsView::undo()
{
    undoOrRedo([this] { processor_.store().undo(); });
}

void ChordsView::redo()
{
    undoOrRedo([this] { processor_.store().redo(); });
}

void ChordsView::undoOrRedo(const std::function<void()>& step)
{
    // Undoing mid-drag would change the chips and the chord row under the pointer.
    if (isDragAndDropActiveIn(*this))
    {
        return;
    }
    editor_.finishTyping();
    const auto before = processor_.store().read(committedCurrentSectionIn);
    changeAndSelect(step, [&] { return slotsToSelectAfterChange(before); });
}

std::optional<progression::SlotRange> ChordsView::slotsToSelectAfterChange(const session::Section& before) const
{
    const auto after = processor_.store().read(committedCurrentSectionIn);
    if (!selectedSlot_ || after.id != before.id)
    {
        return std::nullopt;
    }
    return session::slotAfterChange(before, after, *selectedSlot_)
        .transform([](const std::size_t slot) { return progression::SlotRange{.first = slot, .count = 1}; });
}

void ChordsView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    refresh();
}

void ChordsView::dismissConfirmWithoutSection(const session::Session& session)
{
    if (confirming_ && !session::indexOf(session, *confirming_))
    {
        confirming_.reset();
        confirm_.close();
    }
}

void ChordsView::dismissImportOnSessionChange(const ChordsViewState& state)
{
    if (state_ && (state.session != state_->session || state.currentSection != state_->currentSection))
    {
        importer_.dismissQuestion();
    }
}

ChordsViewState ChordsView::readViewState() const
{
    auto state = processor_.userSettings().read(
        [](const UserSettings& stored)
        {
            return ChordsViewState{.hand = stored.hand,
                                   .fretboard = stored.fretboard,
                                   .leftHanded = stored.leftHanded,
                                   .chordNames = stored.chordNames,
                                   .chordRow = stored.chordRow,
                                   .recordingSettings = stored.recording,
                                   .profile = {},
                                   .session = {},
                                   .scale = {},
                                   .currentSection = {},
                                   .selectedSections = {},
                                   .scaleChordType = {},
                                   .scaleRankingSource = {},
                                   .loopSection = {},
                                   .songMeter = {}};
        });
    processor_.store().read(
        [&state](const ProjectState& project)
        {
            const auto& settings = project.settings;
            state.profile = profileFrom(settings.instrument, state.hand);
            state.session = project.history.shared();
            state.currentSection = project.currentSectionId;
            state.scaleChordType = settings.scaleChordType;
            state.scaleRankingSource = {.sections = settings.scaleRankingSections,
                                        .recordedChords = project.scaleRankingRecordedChords};
            state.loopSection = settings.playbackSettings.loopSection;
        });
    state.scale = songScaleOf(*state.session);
    state.songMeter = processor_.songMeter();
    return state;
}

// Resizing a chord sends a change per mouse move, so detection runs only when the chords change.
std::optional<theory::Scale> ChordsView::songScaleOf(const session::Session& session) const
{
    if (state_ && detectsSameScale(*state_->session, session))
    {
        return state_->scale;
    }
    return session::songScale(session, embeddedCatalogue());
}

void ChordsView::select(const std::optional<std::size_t> slot)
{
    if (slot != selectedSlot_)
    {
        selectedSlot_ = slot;
        chordEditor_.cancelPendingEdit();
    }
    if (state_)
    {
        updateChordEditor();
        chordIdeas_.setSelectedSlot(selectedSlot(*state_));
        updateFretboard();
    }
}

void ChordsView::editNotesAt(const FretClick& click)
{
    editor_.finishTyping();
    const auto* selected = selectedSlot(*state_);
    if (selected == nullptr)
    {
        return;
    }
    const auto slot = *selectedSlot_;
    auto chord = progression::editedAt(selected->chord, {.string = click.string, .fret = click.fret},
                                       fretboardProfile(*state_), embeddedCatalogue());
    if (chordEditor_.hasPendingEdit())
    {
        chordEditor_.changeChordInPendingEdit(std::move(chord));
    }
    else
    {
        applySectionEdit(kChangeChordNotesStep, progression::ReplaceChord{.index = slot, .chord = std::move(chord)});
    }
    audition(slot);
}

const progression::ChordSlot* ChordsView::selectedSlot(const ChordsViewState& state) const
{
    const auto& slots = currentSectionIn(state).slots;
    return selectedSlot_ && *selectedSlot_ < slots.size() ? &slots[*selectedSlot_] : nullptr;
}

std::optional<FretboardChord> ChordsView::selectedChord(const ChordsViewState& state) const
{
    const auto* slot = selectedSlot(state);
    if (!slot)
    {
        return std::nullopt;
    }
    if (!slot->chord)
    {
        return FretboardChord{};
    }
    return fretboardChordOf(*slot->chord, fretboardProfile(state));
}

std::optional<progression::Chord> ChordsView::hoveredChord() const
{
    return recordingEditor_.hoveredChord()
        .or_else([this] { return editor_.hoveredChord(); })
        .or_else([this] { return chordIdeas_.hoveredChord(); });
}

std::optional<FretboardChord> ChordsView::fretboardChord(const ChordsViewState& state) const
{
    if (const auto chord = hoveredChord())
    {
        return fretboardChordOf(*chord, fretboardProfile(state));
    }
    return selectedChord(state);
}

// ReSharper disable CppUseStructuredBinding
FretboardModel ChordsView::fretboardModel(const ChordsViewState& state) const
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
            .chord = fretboardChord(state)};
}
// ReSharper restore CppUseStructuredBinding

void ChordsView::updateFretboard()
{
    const auto model = fretboardModel(*state_);
    fretboard_.setModel(model);
    if (!model.chord || !model.chord->shape)
    {
        lastScrollTarget_.reset();
        return;
    }
    if (const ScrollTarget target{
            .section = state_->currentSection, .slot = selectedSlot_, .hoveredChord = hoveredChord()};
        target != lastScrollTarget_)
    {
        fretboard_.scrollIntoView(*model.chord->shape);
        lastScrollTarget_ = target;
    }
}

void ChordsView::refresh()
{
    const auto findSlotsToSelect = std::exchange(findSlotsToSelectOnRefresh_, nullptr);
    const auto slotsToSelect = findSlotsToSelect ? findSlotsToSelect() : std::nullopt;
    if (slotsToSelect)
    {
        // Set before the chord row selects the slots, or that would cancel the pending edit.
        selectedSlot_ = slotsToSelect->count == 1 ? std::optional(slotsToSelect->first) : std::nullopt;
    }
    showPlayback();
    auto state = readViewState();
    dismissConfirmWithoutSection(*state.session);
    dismissImportOnSessionChange(state);
    keepSectionChoices(state);
    recordingEditor_.setState(state);
    if (state == state_ && !slotsToSelect)
    {
        updateChordEditor();
        return;
    }
    state_ = std::move(state);
    editor_.setLoopEnabled(state_->loopSection);
    editor_.setModel(tabsModel(*state_->session, state_->currentSection, state_->selectedSections),
                     chordRowModel(state_->scale, currentSectionIn(*state_), state_->songMeter, state_->chordNames,
                                   state_->chordRow.grid),
                     slotsToSelect);
    chordIdeas_.setState(*state_, selectedSlot(*state_));
    scaleChoices_.setState(*state_);
    updateFretboard();
    updateChordEditor();
    resized();
    reportSectionPastMaxLength();
}

void ChordsView::keepSectionChoices(ChordsViewState& state)
{
    selectedSections_ = stillSelected(selectedSections_, *state.session, state.currentSection);
    state.selectedSections = selectedSections_;
}

void ChordsView::showProblem(const juce::String& message)
{
    problemPopup_.showWithoutArrow(editor_, message);
    problemTimeout_.startTimer(kProblemDisplayMs);
}

void ChordsView::reportSectionPastMaxLength()
{
    if (!progression::isPastMaxLength(currentSectionIn(*state_), state_->songMeter))
    {
        sectionReportedPastMaxLength_.reset();
        return;
    }
    if (sectionReportedPastMaxLength_ != state_->currentSection)
    {
        sectionReportedPastMaxLength_ = state_->currentSection;
        showProblem(sectionPastMaxLengthMessage());
    }
}

void ChordsView::reportLeftOut(const progression::SlotChanges& changes,
                               juce::String (*const leftOutMessageFor)(std::size_t leftOutCount))
{
    if (changes.insertedSlots.count == 0)
    {
        showProblem(kSectionFullMessage);
        return;
    }
    if (changes.leftOutCount > 0)
    {
        showProblem(leftOutMessageFor(changes.leftOutCount));
    }
}

void ChordsView::dropDraggedSlots(const std::string_view stepName, const std::span<const std::size_t> dragged,
                                  const RowDrop drop, const bool copying)
{
    applySectionEditAndSelect(stepName, slotDropEdit(dragged, drop, copying),
                              [this, copying](const progression::SlotChanges& changes)
                              { return copying ? slotsToSelectAfterAdding(changes) : insertedSlotsOf(changes); });
}

std::optional<progression::SlotRange>
ChordsView::slotsToSelectAfterAdding(const progression::SlotChanges& changes) const
{
    const auto& added = changes.insertedSlots;
    if (added.count == 0)
    {
        return std::nullopt;
    }
    if (!chordEditor_.isOpen())
    {
        return added;
    }
    return progression::SlotRange{.first = changes.indexAfterEdit(*selectedSlot_).value_or(added.first), .count = 1};
}

std::optional<progression::SlotRange>
ChordsView::addSlotsAndSelect(const std::string_view stepName, const progression::SectionEdit& edit,
                              juce::String (*const leftOutMessageFor)(std::size_t leftOutCount))
{
    const auto changes = applySectionEditAndSelect(stepName, edit, [this](const progression::SlotChanges& added)
                                                   { return slotsToSelectAfterAdding(added); });
    reportLeftOut(changes, leftOutMessageFor);
    return insertedSlotsOf(changes);
}

std::optional<progression::SlotRange> ChordsView::dropDraggedChords(const RowDrop drop,
                                                                    const std::span<const DraggedChord> chords)
{
    return addSlotsAndSelect(dropStepName(drop, chords.size()), chordDropEdit(chordsOf(chords), drop),
                             leftOutChordsMessage);
}

void ChordsView::visibilityChanged()
{
    if (!isVisible())
    {
        processor_.stopRecording();
        chordEditor_.close();
    }
}

void ChordsView::resized()
{
    const auto content = viewContentArea(getLocalBounds());
    auto& scaleBar = chordIdeas_.scaleBar();
    auto& popup = chordIdeas_.popup();
    const auto layout = layOutChordsView({.top = content.getY(), .height = content.getHeight()},
                                         {.scaleBar = scaleBar.preferredHeight(),
                                          .section = editor_.preferredHeight(),
                                          .spaceAboveTabs = editor_.spaceAboveTabs(),
                                          .neck = fretboard_.preferredHeight(),
                                          .chordIdeas = popup.preferredHeight()});
    const auto fullWidth = [&content](const VerticalSpan band)
    { return content.withY(band.top).withHeight(band.height); };
    scaleChoices_.panel().setBounds(fullWidth(layout.workArea));
    recordingEditor_.panel().setBounds(fullWidth(layout.workArea));
    scaleBar.setBounds(fullWidth(layout.scaleBar));
    chordEditor_.panel().setBounds(
        fullWidth({.top = layout.workArea.top, .height = layout.scaleBar.bottom() - layout.workArea.top}));
    editor_.setBounds(fullWidth(layout.section));
    fretboard_.setBounds(fullWidth(layout.neck));
    popup.setBounds(fullWidth(layout.chordIdeas));
}

} // namespace guitarcomposer::plugin
