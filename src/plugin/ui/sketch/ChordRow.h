// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/sketch/ChordBlockFit.h"
#include "plugin/sketch/ChordPlacement.h"
#include "plugin/sketch/ChordRowLayout.h"
#include "plugin/sketch/ChordSelection.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/PixelGrid.h"
#include "plugin/ui/components/NumeralPaint.h"
#include "plugin/ui/sketch/ChordColours.h"
#include "plugin/ui/sketch/ChordField.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChordRowModel
{
    sketch::Section section;
    analysis::Meter songMeter;
    std::vector<SlotText> slotTexts;
    GridStep grid = ChordRowSettings{}.grid;
};

enum class ChordRowCommand : std::int32_t
{
    TypeChord = 1,
    Cut,
    Copy,
    Paste,
    Delete,
    DoubleLength,
    HalveLength,
    CopyChordNames
};

enum class LengthChange : std::uint8_t
{
    Double,
    Halve
};

double factorOf(LengthChange change);

class ChordRow final : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget
{
  public:
    struct Callbacks
    {
        std::function<void(std::size_t slot)> auditioned;
        std::function<bool(std::size_t boundary)> restAdded;
        std::function<void(std::vector<std::size_t> slots)> deleted;
        std::function<void(std::vector<std::size_t> slots)> cut;
        std::function<sketch::SlotRange(std::optional<std::size_t> after, std::vector<sketch::ChordSlot> slots)> pasted;
        std::function<void(std::vector<std::size_t> slots, LengthChange change)> lengthsScaled;
        ChordField::ProblemCheck typed;
        ChordField::ProblemCheck checked;
        std::function<std::optional<std::size_t>(std::size_t from, RowDrop drop)> moved;
        std::function<std::optional<std::size_t>(std::size_t from, RowDrop drop)> copied;
        std::function<std::optional<std::size_t>(std::vector<std::size_t> from, RowDrop drop)> movedSeveral;
        std::function<std::optional<std::size_t>(std::vector<std::size_t> from, RowDrop drop)> copiedSeveral;
        std::function<void()> resizeStarted;
        std::function<void(std::size_t slot, double lengthBeats, double gridStepBeats)> resizedTo;
        std::function<void(std::size_t slot, double startBeats, double gridStepBeats)> startMovedTo;
        std::function<void()> resizeEnded;
        std::function<void(std::optional<std::size_t> slot)> selected;
        std::function<void()> selectionChanged;
        std::function<void(RowDrop drop)> chipDropped;
        std::function<void(const juce::File& file, RowDrop drop)> fileDropped;
    };

    explicit ChordRow(Callbacks callbacks);

    void setModel(ChordRowModel model);
    void setVisibleWidth(std::int32_t width);
    void finishTyping();
    void selectAndShow(std::size_t slot);
    void showPlayhead(std::optional<double> writtenBeats);
    [[nodiscard]] std::vector<std::size_t> selectedSlots() const { return selection_.indices(); }
    [[nodiscard]] const ChordRowModel& model() const { return model_; }
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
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
    void fileDragMove(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;

  private:
    enum class DragKind : std::uint8_t
    {
        None,
        Pressed,
        Move,
        ResizeStart,
        ResizeEnd
    };

    struct Landing
    {
        ChordRowLayout layout;
        DragLanding placed;
    };

    struct Drag
    {
        DragKind kind = DragKind::None;
        std::size_t slot = 0;
        std::vector<std::size_t> dragged{};
        std::vector<std::size_t> removedIfMoved{};
        float liftOffset = 0.0f;
        std::optional<RowDrop> drop{};
        /// Counted before the dragged chords are taken out
        std::optional<RowDrop> insertUnderPointer{};
        bool copying = false;
        std::optional<std::int64_t> snappedStep{};
        std::optional<Landing> landing{};

        [[nodiscard]] bool isSeveral() const { return dragged.size() > 1; }
    };

    enum class IncomingDrag : std::uint8_t
    {
        None,
        Chord,
        MidiFile
    };

    struct Hover
    {
        RowTarget target;
        std::optional<RowDrop> offered;
        IncomingDrag incomingDrag = IncomingDrag::None;

        bool operator==(const Hover&) const = default;
    };

    enum class BlockLook : std::uint8_t
    {
        Normal,
        Faded,
        Lifted
    };

    struct BlockText
    {
        juce::String name;
        bool rest = false;
        BlockTextWidths widths;
        ShapedNumeral numeral;
    };

    struct Playhead
    {
        juce::Rectangle<float> line;
        juce::Rectangle<float> head;
    };

    void relayout();
    void shapeBlockTexts();
    [[nodiscard]] NameRoom nameRoom(juce::Rectangle<float> block) const;
    [[nodiscard]] RowScale rowScale() const;
    [[nodiscard]] double gridStepBeats() const;
    [[nodiscard]] float rulerHeight() const;
    [[nodiscard]] RowBand bandAt(float y) const;
    [[nodiscard]] juce::Rectangle<float> rulerArea() const;
    [[nodiscard]] juce::Rectangle<float> gridArea() const;
    [[nodiscard]] juce::Rectangle<float> spanBounds(const RowSpan& span) const;
    [[nodiscard]] juce::Rectangle<float> blockBounds(std::size_t slot) const;
    [[nodiscard]] juce::Rectangle<float> ghostBounds() const;
    [[nodiscard]] float addButtonScale() const;
    [[nodiscard]] float addButtonSize() const;
    [[nodiscard]] juce::Rectangle<float> insertButtonBounds(float x) const;
    [[nodiscard]] Hover hoverAt(juce::Point<float> position) const;
    [[nodiscard]] Hover dropHoverAt(float x, IncomingDrag incomingDrag) const;
    [[nodiscard]] std::optional<Hint> signDropHint() const;
    [[nodiscard]] std::optional<Hint> signDropHintForRowDrag() const;
    [[nodiscard]] std::optional<Hint> signDropHintForIncomingDrag() const;
    [[nodiscard]] std::optional<RowDrop> hoveredGapDrop() const;
    [[nodiscard]] float signOffsetX(const RowSign& sign) const;
    void refreshHover();
    void setHover(const Hover& hover);
    void showHint();
    [[nodiscard]] bool isResizing() const;
    void updateCursor();
    void select(std::optional<std::size_t> slot);
    void select(std::size_t slot, SelectMode mode);
    void selectRange(std::size_t first, std::size_t count);
    void changeSelection(const std::function<void(ChordSelection&)>& change);
    bool selectWithModifiers(const juce::MouseEvent& event);
    void pressBlock(std::size_t slot);
    void selectAndAudition(std::size_t slot);
    bool stepSelection(bool towardsEnd, bool extending);
    void selectAddedRest(std::size_t boundary);
    void scrollToShow(juce::Rectangle<float> area) const;
    void scrollToShowBlock(std::size_t slot) const;
    void showBlockMenu();
    void addCommandGroup(juce::PopupMenu& menu, std::initializer_list<ChordRowCommand> commands) const;
    [[nodiscard]] bool canRun(ChordRowCommand command) const;
    bool runCommandKey(const juce::KeyPress& key);
    bool runIfAllowed(ChordRowCommand command);
    void run(ChordRowCommand command);
    void typeSelected();
    void copySelected();
    void cutSelected();
    void pasteCopied();
    void deleteSelected();
    [[nodiscard]] bool canScaleSelected(LengthChange change) const;
    void scaleSelected(LengthChange change);
    void copySelectedNames() const;
    void keepSelectionWithinSlots();
    [[nodiscard]] bool hasChordAt(std::size_t index) const;
    [[nodiscard]] bool canType(std::size_t index) const;
    [[nodiscard]] juce::Rectangle<float> typedBlockBounds(std::size_t index) const;
    [[nodiscard]] juce::Rectangle<float> typingBounds(std::size_t index) const;
    [[nodiscard]] ChordField::Placement fieldPlacement(std::size_t index) const;
    void openField(std::size_t index);
    void typeNext(std::size_t index);
    [[nodiscard]] std::span<const std::size_t> removedByDrop() const;
    void startMove(const juce::MouseEvent& event);
    void finishMove(const Drag& finished);
    void finishSeveralMove(const Drag& finished);
    void dragResize(float x);
    void dragMove(const juce::MouseEvent& event);
    [[nodiscard]] std::optional<RowDrop> dropAt(float x, bool copying) const;
    void updateDrop(float x, bool copying);
    void autoScrollAt(juce::Point<float> position) const;
    void cancelMove();
    void updateLanding();
    [[nodiscard]] const ChordRowLayout& shownLayout() const;
    void paintMove(juce::Graphics& g) const;
    void paintLifted(juce::Graphics& g) const;
    [[nodiscard]] bool isDragSource(std::size_t slot) const;
    void paintResizeLabel(juce::Graphics& g) const;
    [[nodiscard]] std::optional<Playhead> playhead() const;
    void repaintPlayhead();
    void paintPlayhead(juce::Graphics& g) const;
    [[nodiscard]] std::optional<std::size_t> replacedSlot() const;

    void paintLane(juce::Graphics& g) const;
    void paintRuler(juce::Graphics& g) const;
    void paintBlocks(juce::Graphics& g) const;
    [[nodiscard]] std::optional<juce::Rectangle<float>> shownBlockBounds(std::size_t slot) const;
    void paintBlock(juce::Graphics& g, std::size_t slot, juce::Rectangle<float> area, BlockLook look) const;
    void paintLandingRests(juce::Graphics& g) const;
    void paintBlockFace(juce::Graphics& g, juce::Rectangle<float> area, BlockLook look, const ChordColours& colours,
                        const BlockText& text, bool ringed) const;
    [[nodiscard]] juce::Rectangle<float> blockNameArea(juce::Rectangle<float> block, float sidePadding) const;
    void paintBlockText(juce::Graphics& g, const BlockText& text, juce::Rectangle<float> area, const NameRoom& room,
                        juce::Colour nameColour, juce::Colour numeralColour) const;
    void paintPastEnd(juce::Graphics& g) const;
    void paintSectionEnd(juce::Graphics& g) const;
    void paintRepeatSigns(juce::Graphics& g, juce::Rectangle<float> lane) const;
    void paintGhost(juce::Graphics& g) const;
    [[nodiscard]] bool isMoveBlocked() const;
    [[nodiscard]] std::optional<juce::Rectangle<float>> addButtonBounds() const;
    void paintAddButton(juce::Graphics& g) const;
    [[nodiscard]] juce::Rectangle<float> fillInsertButton(juce::Graphics& g, float x) const;
    [[nodiscard]] float insertButtonRadius(const PixelGrid& pixels) const;
    void paintBlockedInsert(juce::Graphics& g, float x) const;
    void paintInsertLine(const juce::Graphics& g, float x, float top, float width) const;

    Callbacks callbacks_;
    ChordRowModel model_;
    ChordRowLayout layout_;
    [[nodiscard]] BlockText shapedText(const SlotText& texts, bool rest) const;

    std::vector<BlockText> blockTexts_;
    BlockText restText_;
    std::int32_t visibleWidth_ = 0;
    ChordSelection selection_;
    std::vector<sketch::ChordSlot> copied_;
    Hover hover_;
    ChordField field_;
    Drag drag_;
    std::optional<double> playheadBeats_;
};

} // namespace guitarcomposer::plugin
