// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/ChordsView.h"

#include "engine/progression/Repeat.h"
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
#include "plugin/ui/Theme.h"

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

} // namespace

template <typename Change>
auto ChordsView::editSectionWithId(const std::string_view stepName, const session::SectionId id, Change&& change) const
{
    return processor_.editSession(stepName,
                                  [id, &change](session::Session& session)
                                  {
                                      using Result = std::invoke_result_t<Change&, session::Session&, std::size_t>;
                                      const auto index = session::indexOf(session, id);
                                      return index ? change(session, *index) : Result();
                                  });
}

template <typename Change>
auto ChordsView::editSectionWithoutRefresh(const std::string_view stepName, Change&& change) const
{
    return editSectionWithId(stepName, processor_.currentSectionId(),
                             [&change](session::Session& session, const std::size_t index)
                             { return change(session.sections[index]); });
}

template <typename Change> auto ChordsView::editSection(const std::string_view stepName, Change&& change)
{
    return invokeThen([&] { return editSectionWithoutRefresh(stepName, change); }, [this] { refresh(); });
}

bool ChordsView::applySectionEdit(const std::string_view stepName, const progression::SectionEdit& edit)
{
    return editSection(stepName,
                       [this, &edit](session::Section& section)
                       {
                           return progression::applyEditInPlace(section, edit, state_->songMeter) ==
                                  progression::EditOutcome::Changed;
                       });
}

progression::SlotChanges ChordsView::applySectionEditWithoutRefresh(const std::string_view stepName,
                                                                    const progression::SectionEdit& edit) const
{
    return editSectionWithoutRefresh(stepName,
                                     [&](session::Section& section)
                                     {
                                         auto result = progression::applyEdit(section, edit, state_->songMeter);
                                         section = std::move(result.section);
                                         return result.changes;
                                     });
}

void ChordsView::startPendingEdit(const std::string_view stepName)
{
    pendingEdit_.emplace(processor_, stepName, session::PendingEditKind::KeptAtEnd);
}

void ChordsView::changeSectionInPendingEdit(const std::function<void(session::Section&)>& change)
{
    pendingEdit_->change(change);
    refresh();
}

ChordsView::ChordsView(GuitarComposerProcessor& processor)
    : processor_(processor),
      fretboard_(embeddedTunings(),
                 {.onTuningChange = [this](const guitar::Tuning& tuning) { processor_.setTuning(tuning); },
                  .onCapoChange = [this](const std::int32_t capo) { processor_.setCapo(capo); },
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
            const auto pasted = editSectionWithoutRefresh(
                kPasteChordsStep, [&](session::Section& section)
                { return progression::pasteSlots(section, lastSelected, slots, state_->songMeter); });
            refresh(slotsToSelectAfterAdding({.insertedSlots = pasted}));
            reportLeftOut(slots.size() - pasted.count);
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
        .onResizeStart =
            [this](const std::size_t resizedSlotCount)
        {
            startPendingEdit(resizeStepName(resizedSlotCount));
            refresh();
        },
        .onResize =
            [this](const std::vector<std::size_t>& resizedSlots, const std::size_t pressedSlot, const double endBeats,
                   const double gridStepBeats)
        {
            const auto& songMeter = state_->songMeter;
            resizeDragged(
                [&](session::Section& section)
                { progression::resizeSlots(section, resizedSlots, pressedSlot, endBeats, gridStepBeats, songMeter); });
        },
        .onStartEdgeMove =
            [this](const std::size_t slot, const double startBeats, const double gridStepBeats)
        {
            resizeDragged([slot, startBeats, gridStepBeats](session::Section& section)
                          { progression::moveSlotStart(section, slot, startBeats, gridStepBeats); });
        },
        .onResizeEnd = [this] { pendingEdit_.reset(); },
        .onResizeCancel =
            [this]
        {
            // Each resize starts from the lengths before the drag, so an empty one puts them back.
            resizeDragged([](session::Section&) {});
            pendingEdit_.reset();
        },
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
                        .onPassCountChange =
                            [this](const std::int32_t passCount)
                        {
                            changeSectionInPendingEdit(
                                [this, passCount](session::Section& section)
                                {
                                    progression::applyEditInPlace(section, progression::SetPassCount{passCount},
                                                                  state_->songMeter);
                                });
                        },
                        .onClose = [this] { pendingEdit_.reset(); }},
        .onSignMove = [this](const SignPosition target)
        { editSection(kMoveRepeatSignStep, [target](session::Section& section) { moveSign(section, target); }); },
        .onEditChordRequest = [this](const std::size_t slot) { openChordEditor(slot); }};
}

ChordEditor::Callbacks ChordsView::chordEditorCallbacks()
{
    return {.onEditStart = [this] { editor_.finishTyping(); },
            .onEdit = [this] { refresh(); },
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
    if (session::hasEndings(currentSectionIn(*state_->session)))
    {
        editSection(kRemoveEndingsStep, progression::removeEndings);
        return;
    }
    editSection(kAddEndingsStep, [this, firstSelected](session::Section& section)
                { progression::addEndingsAt(section, state_->songMeter, firstSelected); });
}

SectionTabs::Callbacks ChordsView::tabCallbacks()
{
    return {.onOpen = [this](const session::SectionId id) { openSection(id); },
            .onSelectionToggle =
                [this](const session::SectionId id)
            {
                selectedSections_ = toggledSelection(selectedSections_, id, processor_.currentSectionId());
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
    return {.clip = [this] { return sectionClip(currentSectionIn(*state_->session), state_->songMeter); },
            .bpm = [this] { return processor_.playback().tempo(); }};
}

PlaybackButtons::Callbacks ChordsView::playbackCallbacks() const
{
    return {.onPlay = [this] { processor_.playback().playSection(); },
            .onStop = [this] { processor_.playback().stopSection(); },
            .onLoopChange = [this](const bool loop) { processor_.setLoopSection(loop); }};
}

ChordIdeas::Callbacks ChordsView::chordIdeasCallbacks()
{
    return {.onEditStart = [this] { editor_.finishTyping(); },
            .onEdit = [this] { refresh(); },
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
            .beatsLeftInCurrentSection = [this]
            { return progression::beatsLeft(currentSectionIn(*processor_.session()), processor_.songMeter()); },
            .onSectionImport =
                [this](const session::Section& section, const std::size_t leftOut)
            {
                addAndOpen(kImportMidiStep,
                           [&section](session::Session& session) { return session::addSection(session, section); });
                reportLeftOut(leftOut);
            },
            .onChordsImport =
                [this](const RowDrop drop, const std::vector<progression::ChordSlot>& slots, const std::size_t leftOut)
            {
                const auto imported = editSectionWithoutRefresh(kImportMidiStep,
                                                                [&](session::Section& section)
                                                                {
                                                                    return progression::insertSlots(
                                                                        section, drop.index, slots, state_->songMeter,
                                                                        drop.segmentSource);
                                                                });
                refresh(chordEditor_.isOpen()
                            ? slotsToSelectAfterAdding({.insertedSlots = {.first = drop.index, .count = imported}})
                            : std::nullopt);
                reportLeftOut(leftOut + slots.size() - imported);
            }};
}

ScaleChoices::Callbacks ChordsView::scaleChoicesCallbacks()
{
    return {.onEditStart = [this] { editor_.finishTyping(); },
            .onEdit = [this] { refresh(); },
            .onPanelChange = [this](const WorkAreaPanel panel) { openPanel(panel); }};
}

RecordingEditor::Callbacks ChordsView::recordingEditorCallbacks()
{
    return {.onChange = [this] { refresh(); },
            .onPanelChange = [this](const WorkAreaPanel panel) { openPanel(panel); },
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
    refresh();
}

void ChordsView::setWorkAreaVisible(const bool visible)
{
    scaleChoices_.panel().setVisible(visible && workAreaPanel_ == WorkAreaPanel::Scales);
    recordingEditor_.panel().setVisible(visible && workAreaPanel_ == WorkAreaPanel::Record);
}

void ChordsView::showPlayback()
{
    editor_.setPlaybackState(processor_.playback().sectionPlaying(), processor_.playbackSettings().loopSection);
    scaleChoices_.checkAuditionEnded();
    chordIdeas_.checkAuditionEnded();
    const auto beat = processor_.playback().sectionPlayingBeat();
    if (!beat || !state_)
    {
        editor_.setPlayhead(std::nullopt);
        return;
    }
    editor_.setPlayhead(progression::writtenBeatAt(currentSectionIn(*state_->session), *beat));
}

void ChordsView::resizeDragged(const std::function<void(session::Section&)>& resize)
{
    const auto sectionBeforeResize = currentSectionIn(*processor_.committedSession());
    changeSectionInPendingEdit([&](session::Section& section)
                               { resizeFromDragStart(section, sectionBeforeResize, resize); });
}

void ChordsView::pressRepeat(const std::vector<std::size_t>& selected)
{
    const auto toggleRepeat = [&](session::Section& section)
    { progression::toggleRepeat(section, state_->songMeter, selected); };
    if (currentSectionIn(*state_->session).repeat)
    {
        editSection(kRemoveRepeatStep, toggleRepeat);
        return;
    }
    startPendingEdit(kRepeatStep);
    changeSectionInPendingEdit(toggleRepeat);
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
                         changeSectionInPendingEdit([&word](session::Section& section)
                                                    { section.moods = session::toggledMoods(section.moods, word); });
                     },
                     .onClose = [this] { pendingEdit_.reset(); }}};
}

const session::Section& ChordsView::currentSectionIn(const session::Session& session) const
{
    return session.sections[session::indexOf(session, processor_.currentSectionId()).value_or(0)];
}

void ChordsView::openSection(const session::SectionId id)
{
    // On a touch screen, another finger can press a tab during a resize.
    if (pendingEdit_ && pendingEdit_->isPending())
    {
        return;
    }
    editor_.finishTyping();
    if (id != processor_.currentSectionId())
    {
        chordEditor_.close();
    }
    processor_.setCurrentSection(id);
    selectedSections_ = {id};
    refresh();
}

void ChordsView::addAndOpen(const std::string_view stepName,
                            const std::function<std::optional<std::size_t>(session::Session&)>& add)
{
    editor_.finishTyping();
    // An edit runs twice while a shape is tried, which would give the new section two ids.
    chordEditor_.close();
    const auto added =
        processor_.editSession(stepName,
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
    refresh();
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
                   refresh();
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
    refresh();
}

ChordsView::CheckedEntry ChordsView::checkEntry(const session::Session& session, const std::size_t index,
                                                const std::string& typed, const std::string& opened) const
{
    const auto& slots = currentSectionIn(session).slots;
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
    return problemIn(checkEntry(*processor_.session(), index, typed, opened));
}

std::optional<std::string> ChordsView::commitTypedChord(const std::size_t index, const std::string& typed,
                                                        const std::string& opened)
{
    const auto session = processor_.session();
    const auto& section = currentSectionIn(*session);
    const auto entry = checkEntry(*session, index, typed, opened);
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
    const auto session = processor_.session();
    if (const auto& slots = currentSectionIn(*session).slots; slot < slots.size() && slots[slot].chord)
    {
        processor_.playback().audition(MidiClip{.name = {}, .chords = {slots[slot].chord->midiNotes}});
    }
}

void ChordsView::undo()
{
    undoOrRedo([this] { processor_.undo(); });
}

void ChordsView::redo()
{
    undoOrRedo([this] { processor_.redo(); });
}

void ChordsView::undoOrRedo(const std::function<void()>& step)
{
    // Undoing mid-drag would change the chips and the chord row under the pointer.
    if (isDragAndDropActiveIn(*this))
    {
        return;
    }
    editor_.finishTyping();
    const auto before = currentSectionIn(*processor_.committedSession());
    step();
    refresh(slotsToSelectAfterChange(before));
}

std::optional<progression::SlotRange> ChordsView::slotsToSelectAfterChange(const session::Section& before) const
{
    if (!selectedSlot_ || processor_.currentSectionId() != before.id)
    {
        return std::nullopt;
    }
    return session::slotAfterChange(before, currentSectionIn(*processor_.committedSession()), *selectedSlot_)
        .transform([](const std::size_t slot) { return progression::SlotRange{.first = slot, .count = 1}; });
}

void ChordsView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    if (processor_.changeCount() != refreshedAtChange_)
    {
        refresh();
    }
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
                                   .songMeter = {}};
        });
    state.profile = processor_.profileWith(state.hand);
    state.session = processor_.session();
    state.currentSection = processor_.currentSectionId();
    state.scale = songScaleOf(*state.session);
    state.scaleChordType = processor_.scaleChordType();
    state.scaleRankingSource = processor_.scaleRankingSource();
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
    const auto session = processor_.session();
    const auto& slots = currentSectionIn(*session).slots;
    if (!selectedSlot_ || !state_ || *selectedSlot_ >= slots.size())
    {
        return;
    }
    const auto slot = *selectedSlot_;
    auto chord = progression::editedAt(slots[slot].chord, {.string = click.string, .fret = click.fret},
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
    const auto& slots = currentSectionIn(*state.session).slots;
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

void ChordsView::refresh(const std::optional<progression::SlotRange> slotsToSelect)
{
    if (slotsToSelect)
    {
        // Set before the chord row selects the slots, or that would cancel the pending edit.
        selectedSlot_ = slotsToSelect->count == 1 ? std::optional(slotsToSelect->first) : std::nullopt;
    }
    refreshedAtChange_ = processor_.changeCount();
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
    editor_.setModel(tabsModel(*state_->session, state_->currentSection, state_->selectedSections),
                     chordRowModel(state_->scale, currentSectionIn(*state_->session), state_->songMeter,
                                   state_->chordNames, state_->chordRow.grid),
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
    if (!progression::isPastMaxLength(currentSectionIn(*state_->session), state_->songMeter))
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

void ChordsView::reportLeftOut(const std::size_t leftOut)
{
    if (leftOut > 0)
    {
        showProblem(leftOutMessage(leftOut));
    }
}

void ChordsView::dropDraggedSlots(const std::string_view stepName, const std::span<const std::size_t> dragged,
                                  const RowDrop drop, const bool copying)
{
    const auto changes = applySectionEditWithoutRefresh(stepName, slotDropEdit(dragged, drop, copying));
    if (changes.insertedSlots.count == 0)
    {
        refresh();
        return;
    }
    refresh(copying ? slotsToSelectAfterAdding(changes) : changes.insertedSlots);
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

std::optional<progression::SlotRange> ChordsView::dropDraggedChords(const RowDrop drop,
                                                                    const std::span<const DraggedChord> chords)
{
    const auto dropped =
        editSectionWithoutRefresh(dropStepName(drop, chords.size()), [&](session::Section& section)
                                  { return dropChords(section, drop, chordsOf(chords), state_->songMeter); });
    if (!dropped)
    {
        refresh();
        showProblem(kSectionFullMessage);
        return std::nullopt;
    }
    const std::vector replaced(drop.kind == DropKind::Replace ? 1 : 0, drop.index);
    refresh(slotsToSelectAfterAdding({.erasedSlots = replaced, .insertedSlots = *dropped}));
    if (const auto leftOutChordCount = chords.size() - dropped->count; leftOutChordCount > 0)
    {
        showProblem(leftOutChordsMessage(leftOutChordCount));
    }
    return dropped;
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
    const auto content = viewContent(*this);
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
