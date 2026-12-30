// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordBlockFit.h"
#include "plugin/chords/ChordRowLayout.h"
#include "plugin/chords/ChordSelection.h"
#include "plugin/chords/ChordText.h"
#include "plugin/chords/PlayheadFollower.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/PixelGrid.h"
#include "plugin/ui/chords/ChordColours.h"
#include "plugin/ui/chords/ChordDrag.h"
#include "plugin/ui/chords/ChordField.h"
#include "plugin/ui/chords/RectangleDrag.h"
#include "plugin/ui/chords/RepeatCount.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChordRowModel
{
    session::Section section;
    theory::Meter songMeter;
    std::vector<SlotText> slotTexts;
    GridStep grid = ChordRowSettings{}.grid;
};

enum class ChordRowCommand : std::int32_t
{
    TypeChord = 1,
    Repeat,
    Endings,
    Cut,
    Copy,
    Paste,
    Delete,
    DoubleLength,
    HalveLength,
    CopyChordNames,
    EditChord
};

enum class LengthChange : std::uint8_t
{
    Double,
    Halve
};

class ChordRow final : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget
{
  public:
    struct Callbacks
    {
        std::function<void(std::size_t slot)> onAudition;
        std::function<bool(RowDrop drop)> onAddRest;
        std::function<void(std::vector<std::size_t> slots)> onDelete;
        std::function<void(std::vector<std::size_t> slots)> onCut;
        std::function<void(std::optional<std::size_t> lastSelected, std::vector<progression::ChordSlot> slots)> onPaste;
        std::function<void(LengthChange change, const progression::MultiplySlotLengths& edit)> onLengthsChange;
        ChordField::ProblemCheck onCommit;
        ChordField::ProblemCheck checked;
        std::function<void(std::vector<std::size_t> dragged, RowDrop drop)> onMove;
        std::function<void(std::vector<std::size_t> dragged, RowDrop drop)> onCopy;
        std::function<void(std::size_t resizedSlotCount)> onResizeStart;
        std::function<void(std::vector<std::size_t> resizedSlots, std::size_t pressedSlot, double endBeats,
                           double gridStepBeats)>
            onResize;
        std::function<void(std::size_t slot, double startBeats, double gridStepBeats)> onStartEdgeMove;
        std::function<void()> onResizeEnd;
        std::function<void()> onResizeCancel;
        std::function<void(std::optional<std::size_t> slot)> onSelect;
        std::function<void()> onSelectionChange;
        std::function<void()> onHoveredChordChange;
        std::function<void()> onSelectionRectangleChange;
        std::function<bool()> isRepeatEnabled;
        std::function<void()> onRepeatClick;
        std::function<void(std::size_t firstSelected)> onEndingsClick;
        std::function<std::optional<progression::SlotRange>(RowDrop drop, std::span<const DraggedChord> chords)>
            onChordsDrop;
        std::function<void(const juce::File& file, RowDrop drop)> onFileDrop;
        RepeatCount::Callbacks repeatCount;
        std::function<void(SignPosition target)> onSignMove;
        std::function<void(std::size_t slot)> onEditChordRequest;
    };

    explicit ChordRow(Callbacks callbacks);
    ~ChordRow() override;

    void setModel(ChordRowModel model, std::optional<progression::SlotRange> slotsToSelect);
    void setVisibleWidth(std::int32_t width);
    void finishTyping();
    bool openRepeatCount();
    void clearSelection();
    void selectAndScrollTo(progression::SlotRange range);
    /// While a chord is edited, one chord at a time can be selected.
    /// Rests, repeat signs and the buttons that add a bar can't be clicked.
    void setEditingChord(bool editing);
    void setPlayhead(std::optional<double> writtenBeats);
    void setPlaying(bool playing);
    [[nodiscard]] std::vector<std::size_t> selectedSlots() const { return selection_.indices(); }
    [[nodiscard]] bool isResizing() const;
    [[nodiscard]] std::optional<progression::Chord> hoveredChord() const;
    [[nodiscard]] std::optional<juce::Rectangle<std::int32_t>> selectionRectangle() const;
    [[nodiscard]] const ChordRowModel& model() const { return model_; }
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void lookAndFeelChanged() override;

    bool isInterestedInDragSource(const SourceDetails& details) override;
    void itemDragEnter(const SourceDetails& details) override;
    void itemDragMove(const SourceDetails& details) override;
    void itemDragExit(const SourceDetails& details) override;
    void itemDropped(const SourceDetails& details) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;
    void fileDragMove(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;

  private:
    enum class DragKind : std::uint8_t
    {
        None,
        Pressed,
        Move,
        ResizeStartEdge,
        ResizeEndEdge,
        SignPressed,
        SignDragged,
        Rectangle
    };

    struct DropPreview
    {
        ChordRowLayout layout;
        progression::SlotRange droppedSlots;
    };

    struct SignDrag
    {
        RowSign from;
        SignPosition target;
    };

    struct Drag
    {
        DragKind kind = DragKind::None;
        std::size_t pressedSlot = 0;
        float mouseDownX = 0.0f;
        double pressedEdgeBeats = 0.0;
        std::vector<std::size_t> dragged{};
        std::vector<std::size_t> erasedIfMoved{};
        float dragOffsetX = 0.0f;
        std::optional<RowDrop> drop{};
        /// Counted before the dragged chords are removed
        std::optional<RowDrop> insertUnderPointer{};
        bool copying = false;
        bool rejected = false;
        std::optional<std::int64_t> snappedStep{};
        std::optional<DropPreview> preview{};
        std::optional<SignDrag> sign{};
        std::optional<RectangleDrag> rectangleDrag{};

        [[nodiscard]] bool isMultiple() const { return dragged.size() > 1; }
    };

    enum class IncomingDrag : std::uint8_t
    {
        None,
        Chord,
        MidiFile
    };

    struct Hover
    {
        RowHit hit;
        std::optional<RowDrop> insertDrop;
        IncomingDrag incomingDrag = IncomingDrag::None;

        bool operator==(const Hover&) const = default;
    };

    enum class BlockLook : std::uint8_t
    {
        Normal,
        Faded,
        Disabled,
        Dragged
    };

    struct BlockText
    {
        juce::String name;
        bool rest = false;
        BlockTextWidths widths;
        ShapedNumeral numeral;
    };

    struct IncomingChords
    {
        std::vector<DraggedChord> chords;
        std::vector<BlockText> texts;
        std::optional<RowDrop> drop;
        std::optional<DropPreview> preview;
    };

    struct Playhead
    {
        juce::Rectangle<float> line;
        juce::Rectangle<float> head;
    };

    void relayout();
    void updateSize();
    [[nodiscard]] ChordRowLayout layoutOf(const session::Section& section) const;
    void shapeBlockTexts();
    [[nodiscard]] BlockSizes blockSizes(juce::Rectangle<float> block) const;
    [[nodiscard]] RowWidths rowWidths() const;
    [[nodiscard]] double gridStepBeats() const;
    [[nodiscard]] float rulerHeight() const;
    [[nodiscard]] RowArea areaAt(float y) const;
    [[nodiscard]] juce::Rectangle<float> rulerArea() const;
    [[nodiscard]] juce::Rectangle<float> laneArea() const;
    [[nodiscard]] juce::Rectangle<float> spanBounds(const RowSpan& span) const;
    [[nodiscard]] juce::Rectangle<float> signBounds(const RowSign& sign) const;
    [[nodiscard]] juce::Rectangle<float> blockBounds(std::size_t slot) const;
    [[nodiscard]] juce::Rectangle<float> openedForInsert(juce::Rectangle<float> area, std::size_t index) const;
    [[nodiscard]] juce::Rectangle<float> addBlockButtonBounds(const ChordRowLayout& layout) const;
    [[nodiscard]] float insertButtonScale() const;
    [[nodiscard]] float insertButtonSize() const;
    [[nodiscard]] juce::Rectangle<float> insertButtonBoundsAt(float x) const;
    [[nodiscard]] Hover hoverAt(juce::Point<float> position) const;
    [[nodiscard]] Hover dropHoverAt(float x, IncomingDrag incomingDrag) const;
    [[nodiscard]] RowDrop incomingDropAt(float x) const;
    void setIncomingDragX(float x);
    void endIncomingDrag();
    void setIncomingChords(std::span<const DraggedChord> chords);
    void setIncomingDrop(RowDrop drop);
    void updateIncomingPreview();
    [[nodiscard]] std::optional<DropPreview>
    makeDropPreview(const std::function<std::optional<progression::SlotRange>(session::Section&)>& dropInto) const;
    [[nodiscard]] const DropPreview* dropPreview() const;
    [[nodiscard]] std::optional<Hint> signDropHint() const;
    [[nodiscard]] std::optional<Hint> signDropHintForRowDrag() const;
    [[nodiscard]] std::string_view hoverAction() const;
    [[nodiscard]] std::optional<Hint> signHintForHover() const;
    [[nodiscard]] std::optional<RowDrop> hoveredGapDrop() const;
    [[nodiscard]] std::optional<RowDrop> rejectedInsertDrop() const;
    [[nodiscard]] std::optional<RowDrop> openedGapDrop() const;
    [[nodiscard]] std::optional<RowDrop> insertButtonDrop() const;
    [[nodiscard]] float signOffsetX(const RowSign& sign) const;
    [[nodiscard]] InsertLineSizes insertLineSizes() const;
    [[nodiscard]] InsertLine insertLine(RowDrop drop) const;
    [[nodiscard]] std::optional<SignKind> hintedSign() const;
    [[nodiscard]] std::optional<Hint> signHint() const;
    void refreshHover();
    void setHover(const Hover& hover);
    void showHint();
    void updateCursor();
    void select(std::optional<std::size_t> slot);
    void select(std::size_t slot, SelectMode mode);
    void selectRange(std::size_t first, std::size_t count);
    void changeSelection(const std::function<void(ChordSelection&)>& change);
    bool selectWithModifiers(const juce::MouseEvent& event);
    [[nodiscard]] std::vector<std::size_t> draggedSlotsFor(std::size_t pressedSlot) const;
    void pressBlock(std::size_t slot, float mouseDownX);
    void pressEdge(const RowHit& edge, float mouseDownX);
    void pressEmptyArea(const juce::MouseEvent& event);
    void resizeRectangle(const juce::MouseEvent& event);
    [[nodiscard]] std::vector<juce::Rectangle<std::int32_t>> blockAreas() const;
    void cancelRectangleDrag();
    void cancelResize();
    void finishRectangleDrag(const RectangleDrag& finished);
    void selectAndAudition(std::size_t slot);
    bool stepSelection(bool towardsEnd, bool extending);
    void stepSelectionToNextChord(bool towardsEnd);
    void addAndSelectRest(RowDrop drop);
    void scrollIntoView(juce::Rectangle<float> area) const;
    void scrollBlockIntoView(std::size_t slot) const;
    [[nodiscard]] bool isDraggingOrTyping();
    void followPlayhead();
    void showBlockMenu();
    void addCommandGroup(juce::PopupMenu& menu, std::span<const ChordRowCommand> commands) const;
    [[nodiscard]] const char* commandLabel(ChordRowCommand command) const;
    [[nodiscard]] bool canRun(ChordRowCommand command) const;
    [[nodiscard]] bool canChangeEndings() const;
    bool runCommandKey(const juce::KeyPress& key);
    bool runIfAllowed(ChordRowCommand command);
    void run(ChordRowCommand command);
    void typeSelected();
    void copySelected();
    void cutSelected();
    void pasteCopied();
    void deleteSelected();
    [[nodiscard]] progression::MultiplySlotLengths lengthChangeEdit(LengthChange change) const;
    [[nodiscard]] bool canChangeSelectedLengths(LengthChange change) const;
    void changeSelectedLengths(LengthChange change);
    void copySelectedNames() const;
    void clampSelectionToSlots();
    [[nodiscard]] bool hasChordAt(std::size_t index) const;
    [[nodiscard]] bool canType(std::size_t index) const;
    [[nodiscard]] juce::Rectangle<float> typedBlockBounds(std::size_t index) const;
    [[nodiscard]] juce::Rectangle<float> typingBounds(std::size_t index) const;
    [[nodiscard]] ChordField::Geometry fieldGeometry(std::size_t index) const;
    void openField(std::size_t index);
    void typeNext(std::size_t index);
    [[nodiscard]] std::span<const std::size_t> erasedByDrop() const;
    void startMove(const juce::MouseEvent& event);
    void finishDrag(const Drag& finished);
    void finishMove(const Drag& finished);
    void dragResize(float x);
    void dragMove(const juce::MouseEvent& event);
    [[nodiscard]] std::optional<RowDrop> dropAt(float x, bool copying) const;
    void updateDrop(float x, bool copying);
    void autoScrollAt(juce::Point<float> position) const;
    Drag resetDrag();
    void cancelDrag();
    void pressSign(std::size_t index, float mouseDownX);
    void startSignDrag(const juce::MouseEvent& event);
    void dragSign(const juce::MouseEvent& event);
    void finishSignDrag(const SignDrag& finished) const;
    [[nodiscard]] const SignDrag* currentSignDrag() const;
    void drawDraggedSign(juce::Graphics& g) const;
    void updatePreview();
    [[nodiscard]] const ChordRowLayout& drawnLayout() const;
    void drawMove(juce::Graphics& g) const;
    void drawDragged(juce::Graphics& g) const;
    void drawIncomingChords(juce::Graphics& g) const;
    [[nodiscard]] bool isDragSource(std::size_t slot) const;
    void drawResizeLabel(juce::Graphics& g) const;
    [[nodiscard]] std::optional<Playhead> playhead() const;
    void repaintPlayhead();
    void drawPlayhead(juce::Graphics& g) const;
    [[nodiscard]] std::optional<std::size_t> replacedSlot() const;
    [[nodiscard]] std::optional<juce::Rectangle<std::int32_t>> repeatCountBounds() const;
    [[nodiscard]] std::optional<RowSpan> repeatCountSpanIn(const ChordRowLayout& layout) const;
    void layOutRepeatCount();

    void drawLane(juce::Graphics& g) const;
    void drawRuler(juce::Graphics& g) const;
    void drawEndingBrackets(juce::Graphics& g) const;
    void drawBarErrors(juce::Graphics& g) const;
    void drawBlocks(juce::Graphics& g) const;
    [[nodiscard]] std::optional<juce::Rectangle<float>> drawnBlockBounds(std::size_t slot) const;
    void drawBlock(juce::Graphics& g, std::size_t slot, juce::Rectangle<float> area, BlockLook look) const;
    [[nodiscard]] BlockLook blockLook(std::size_t slot, bool faded) const;
    [[nodiscard]] juce::Rectangle<float> blockNameArea(juce::Rectangle<float> block, float sidePadding) const;
    void drawBlockFace(juce::Graphics& g, juce::Rectangle<float> area, BlockLook look, const ChordColours& colours,
                       const BlockText& text, bool ringed) const;
    void drawBlockText(juce::Graphics& g, const BlockText& text, juce::Rectangle<float> area, const BlockSizes& sizes,
                       juce::Colour nameColour, juce::Colour numeralColour) const;
    void drawPastEnd(juce::Graphics& g) const;
    void drawSectionEnd(juce::Graphics& g) const;
    void drawRepeatSigns(juce::Graphics& g) const;
    void drawAddBlockButton(juce::Graphics& g) const;
    [[nodiscard]] bool isMoveRejected() const;
    [[nodiscard]] bool isIncomingDropRejected(std::size_t index) const;
    [[nodiscard]] std::optional<juce::Rectangle<float>> insertButtonBounds() const;
    void drawInsertButton(juce::Graphics& g) const;
    [[nodiscard]] juce::Rectangle<float> fillInsertButton(juce::Graphics& g, float x) const;
    [[nodiscard]] float insertButtonRadius(const PixelGrid& pixels) const;
    void drawRejectedInsert(juce::Graphics& g, float x) const;
    void drawInsertLine(const juce::Graphics& g, float x, float top, float width) const;

    Callbacks callbacks_;
    ChordRowModel model_;
    ChordRowLayout layout_;
    [[nodiscard]] BlockText shapedText(const SlotText& texts, bool rest) const;

    std::vector<BlockText> blockTexts_;
    std::int32_t visibleWidth_ = 0;
    ChordSelection selection_;
    std::vector<progression::ChordSlot> copied_;
    Hover hover_;
    ChordField field_;
    RepeatCount repeatCount_;
    Drag drag_;
    IncomingChords incoming_;
    std::optional<double> playheadBeats_;
    PlayheadFollower playheadFollower_;
    bool playing_ = false;
    bool editingChord_ = false;
};

} // namespace guitarcomposer::plugin
