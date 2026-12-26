// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RecordPanel.h"

#include "plugin/Utf8Text.h"
#include "plugin/chords/ChipRowLayout.h"
#include "plugin/chords/ChordSelection.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordCards.h"
#include "plugin/ui/chords/ChordColours.h"
#include "plugin/ui/chords/ChordRowHint.h"
#include "plugin/ui/chords/SelectModifiers.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <algorithm>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr auto kEmptyText = "Press record and play. Your chords and notes show up here.";
constexpr auto kNotDraggableHint = "Click to play and select it. Ctrl+click or Shift+click to select more.";
constexpr auto kChordHint = "Click to play and select it. Drag it onto the chords to add it. "
                            "Ctrl+click or Shift+click to select more.";
constexpr auto kMenuHint = "Right-click to delete it or detect the scale.";
constexpr auto kMenuHintWhileRecording = "Right-click to detect the scale.";
constexpr auto kDraggedChordHint = "Drop it to add it here. Drop it on a chord to replace that chord.";
constexpr auto kDraggedChordsHint = "Drop them to add them here, one bar each.";
constexpr auto kSingleNotesLeftOutHint = "Single notes are left out.";
constexpr auto kDraggedSingleNotesHint = "Single notes can't be added to a section.";
static_assert(progression::kMaxChordNotes == 8, "The hints below name the limit.");
constexpr auto kChordsWithTooManyNotesLeftOutHint = "Chords with more than 8 notes are left out.";
constexpr auto kDraggedChordsWithTooManyNotesHint = "Chords with more than 8 notes can't be added to a section.";
constexpr auto kMultipleSelectedHint = "Drag them onto the chords to add them. Ctrl+click to add or remove one.";
constexpr auto kNotDraggableMultipleHint = "Ctrl+click to add or remove one.";
constexpr auto kMultipleMenuHint = "Right-click them to detect the scale, or press Delete to delete them.";
constexpr auto kMultipleMenuHintWhileRecording = "Right-click them to detect the scale.";
constexpr auto kSelectionRectangleHint =
    "Hold Ctrl or Shift when you start dragging to keep the chords already selected.";
constexpr std::int32_t kDetectScaleItem = 1;
constexpr std::int32_t kDeleteItem = 2;

juce::String selectedCountLabel(const std::size_t count)
{
    return juce::String(count) + " selected";
}

juce::Rectangle<std::int32_t> rectangleIncluding(const juce::Point<std::int32_t> first,
                                                 const juce::Point<std::int32_t> second)
{
    return juce::Rectangle(first, second).withTrimmedRight(-1).withTrimmedBottom(-1);
}

} // namespace

class RecordPanel::ChipList final : public Component
{
  public:
    explicit ChipList(RecordPanel& panel) : panel_(panel)
    {
        setWantsKeyboardFocus(true);
        setHint(*this, {});
    }

    void setChords(std::vector<RecordedChord> chords)
    {
        clearIfChordsChanged(selection_, chords);
        if (rectangleDrag_)
        {
            clearIfChordsChanged(rectangleDrag_->selectionBefore, chords);
        }
        chords_ = std::move(chords);
        if (hovered_ && *hovered_ >= chords_.size())
        {
            hovered_.reset();
        }
        if (pressed_ && *pressed_ >= chords_.size())
        {
            pressed_.reset();
            chordToSelectOnRelease_.reset();
        }
        shapeTexts();
        layOut();
        if (!isDragAndDropActiveIn(*this))
        {
            showHint();
        }
    }

    void setDeleteEnabled(const bool enabled) { deleteEnabled_ = enabled; }

    void clearSelection()
    {
        changeSelection([](ChordSelection& selection) { selection.clear(); });
    }

    [[nodiscard]] bool isSelectingWithRectangle() const { return rectangleDrag_.has_value(); }

    [[nodiscard]] std::size_t chordCount() const { return chords_.size(); }

    [[nodiscard]] std::optional<std::size_t> hoveredChordIndex() const { return hovered_; }

    void layOut()
    {
        const auto& viewport = panel_.viewport_;
        const auto widthBesideScrollBar = viewport.getWidth() - viewport.getScrollBarThickness();
        const auto gap = scaledToFont(*this, Metrics::kRecordedChipGap);
        const auto padding = scaledToFont(*this, Metrics::kRecordedListPadding);
        columns_ = recordedChipColumns(widthBesideScrollBar, scaledToFont(*this, Metrics::kRecordedChipMinWidth), gap);
        const auto spans = layoutChipRow(columns_, columns_, widthBesideScrollBar, gap);
        chipAreas_.clear();
        for (std::size_t chordIndex = 0; chordIndex < chords_.size(); ++chordIndex)
        {
            const auto row = static_cast<std::int32_t>(chordIndex / columns_);
            const auto& span = spans[chordIndex % columns_];
            chipAreas_.emplace_back(span.left, padding + numberHeightWithGap() + row * rowHeightWithGap(), span.width,
                                    scaledToFont(*this, Metrics::kScaleChipHeight));
        }
        const auto rows = static_cast<std::int32_t>((chords_.size() + columns_ - 1) / columns_);
        const auto rowsHeight =
            rows == 0 ? 0 : 2 * padding + rows * rowHeightWithGap() - scaledToFont(*this, Metrics::kRecordedRowGap);
        const bool needsScrollBar = rowsHeight > viewport.getHeight();
        setSize(needsScrollBar ? widthBesideScrollBar : viewport.getWidth(),
                std::max(rowsHeight, viewport.getHeight()));
        repaint();
    }

    [[nodiscard]] juce::Rectangle<std::int32_t> chipRowArea(const std::size_t chordIndex) const
    {
        const auto chip = chipAreas_[chordIndex];
        return chip.withTop(chip.getY() - numberHeightWithGap()).withX(0).withWidth(getWidth());
    }

    void lookAndFeelChanged() override
    {
        shapeTexts();
        layOut();
    }

    void paint(juce::Graphics& g) override
    {
        const auto clip = g.getClipBounds();
        const auto pixels = pixelGridOf(g, *this);
        for (std::size_t chordIndex = 0; chordIndex < chords_.size(); ++chordIndex)
        {
            if (chipRowArea(chordIndex).intersects(clip))
            {
                drawNumberAndLine(g, chordIndex);
                const auto area = chipAreas_[chordIndex];
                paintChordChip(g, *this, area, faceOf(chordIndex), hovered_ == chordIndex);
                if (selection_.contains(chordIndex))
                {
                    paintSelectionRing(g, paletteOf(*this), area.toFloat(), Metrics::kControlRadius, pixels);
                }
            }
        }
        if (rectangleDrag_ && rectangleDrag_->rectangle)
        {
            paintSelectionRectangle(g, paletteOf(*this), rectangleDrag_->rectangle->toFloat(), pixels);
        }
    }

    void mouseMove(const juce::MouseEvent& event) override { setHovered(chipAt(event.getPosition())); }

    void mouseExit(const juce::MouseEvent&) override { setHovered(std::nullopt); }

    void mouseDown(const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
        const auto chordIndex = chipAt(event.getPosition());
        if (!chordIndex)
        {
            pressEmptyArea(event);
            return;
        }
        if (event.mods.isPopupMenu())
        {
            if (!selection_.contains(*chordIndex))
            {
                changeSelection([chordIndex](ChordSelection& selection) { selection.selectOnly(*chordIndex); });
            }
            showMenu();
            return;
        }
        pressed_ = chordIndex;
        const auto mode = selectModeOf(event.mods);
        if (mode == SelectMode::Only && selection_.isInMultiSelection(*chordIndex))
        {
            chordToSelectOnRelease_ = chordIndex;
            return;
        }
        selectAndPlay(*chordIndex, mode);
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (rectangleDrag_ && event.source.hasMovedSignificantlySincePressed())
        {
            resizeRectangle(event);
            return;
        }
        if (!pressed_ || !canStartChipDrag(*this, event))
        {
            return;
        }
        chordToSelectOnRelease_.reset();
        startDrag(*std::exchange(pressed_, std::nullopt), event.getMouseDownPosition());
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (std::exchange(rectangleDrag_, std::nullopt))
        {
            repaint();
        }
        pressed_.reset();
        if (const auto chordIndex = std::exchange(chordToSelectOnRelease_, std::nullopt))
        {
            selectAndPlay(*chordIndex, SelectMode::Only);
        }
        showHint();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
        {
            deleteSelected();
            return true;
        }
        if (key == juce::KeyPress::escapeKey && rectangleDrag_)
        {
            cancelRectangleDrag();
            return true;
        }
        if (key == juce::KeyPress::escapeKey && !selection_.empty())
        {
            clearSelection();
            return true;
        }
        return false;
    }

  private:
    struct RectangleDrag
    {
        juce::Point<std::int32_t> start;
        ChordSelection selectionBefore;
        bool addsToSelection = false;
        std::optional<juce::Rectangle<std::int32_t>> rectangle{};
    };

    void clearIfChordsChanged(ChordSelection& selection, const std::vector<RecordedChord>& chords) const
    {
        selection.clampTo(chords.size());
        if (!areSameChords(chords_, chords, selection.indices()))
        {
            selection.clear();
        }
    }

    void pressEmptyArea(const juce::MouseEvent& event)
    {
        if (event.mods.isPopupMenu())
        {
            clearSelection();
            return;
        }
        const bool addsToSelection = selectModeOf(event.mods) != SelectMode::Only;
        rectangleDrag_ = {
            .start = event.getPosition(), .selectionBefore = selection_, .addsToSelection = addsToSelection};
        if (!addsToSelection)
        {
            clearSelection();
        }
        beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
    }

    void resizeRectangle(const juce::MouseEvent& event)
    {
        const auto screenPosition = event.getScreenPosition();
        autoScrollParentViewport(*this, event.position, 0);
        rectangleDrag_->rectangle = rectangleIncluding(rectangleDrag_->start, getLocalPoint(nullptr, screenPosition))
                                        .getIntersection(getLocalBounds());
        selectTouchedChords();
        showHint();
        repaint();
    }

    void cancelRectangleDrag()
    {
        const auto cancelled = std::exchange(rectangleDrag_, std::nullopt);
        changeSelection([&](ChordSelection& selection) { selection = cancelled->selectionBefore; });
        showHint();
        repaint();
    }

    void selectTouchedChords()
    {
        std::vector<std::size_t> touchedChords;
        for (std::size_t chordIndex = 0; chordIndex < chipAreas_.size(); ++chordIndex)
        {
            if (chipAreas_[chordIndex].intersects(*rectangleDrag_->rectangle))
            {
                touchedChords.push_back(chordIndex);
            }
        }
        changeSelection(
            [&](ChordSelection& selection)
            {
                selection = rectangleDrag_->addsToSelection ? rectangleDrag_->selectionBefore : ChordSelection{};
                selection.add(touchedChords);
            });
    }

    [[nodiscard]] std::int32_t numberHeightWithGap() const
    {
        return scaledToFont(*this, Metrics::kRecordedNumberHeight) +
               scaledToFont(*this, Metrics::kRecordedNumberBottomGap);
    }

    [[nodiscard]] std::int32_t rowHeightWithGap() const
    {
        return numberHeightWithGap() + scaledToFont(*this, Metrics::kScaleChipHeight) +
               scaledToFont(*this, Metrics::kRecordedRowGap);
    }

    void selectAndPlay(const std::size_t chordIndex, const SelectMode mode)
    {
        changeSelection([&](ChordSelection& selection) { selection.select(chordIndex, mode); });
        if (selection_.contains(chordIndex) && panel_.callbacks_.onPlay)
        {
            panel_.callbacks_.onPlay(chordIndex);
        }
    }

    void startDrag(const std::size_t pressedChord, const juce::Point<std::int32_t> mouseDownPosition)
    {
        const auto chordsToDrag = selection_.contains(pressedChord) ? selection_.indices() : std::vector{pressedChord};
        const auto draggable = draggableAmong(chordsToDrag);
        setHint(*this, dragHint(draggable, chordsToDrag));
        if (draggable.empty())
        {
            return;
        }
        std::vector<DraggedChord> dragged;
        std::vector<ChipFace> faces;
        std::size_t grabbedChipIndex = 0;
        for (const auto chordIndex : draggable)
        {
            if (chordIndex == pressedChord)
            {
                grabbedChipIndex = dragged.size();
            }
            dragged.push_back({.chord = chords_[chordIndex].chord, .text = chords_[chordIndex].text});
            faces.push_back(faceOf(chordIndex));
        }
        startChipDrag(*this, std::move(dragged), faces, grabbedChipIndex, chipAreas_[pressedChord], mouseDownPosition);
    }

    [[nodiscard]] std::vector<std::size_t> draggableAmong(const std::vector<std::size_t>& chords) const
    {
        return chords |
               std::views::filter([this](const std::size_t chordIndex)
                                  { return canBeAddedToSection(chords_[chordIndex]); }) |
               std::ranges::to<std::vector>();
    }

    [[nodiscard]] Hint dragHint(const std::vector<std::size_t>& draggable,
                                const std::vector<std::size_t>& chordsToDrag) const
    {
        const auto chordAt = [this](const std::size_t chordIndex) -> const RecordedChord&
        { return chords_[chordIndex]; };
        juce::StringArray sentences;
        if (!draggable.empty())
        {
            sentences.add(draggable.size() == 1 ? kDraggedChordHint : kDraggedChordsHint);
        }
        if (std::ranges::any_of(chordsToDrag, isSingleNote, chordAt))
        {
            sentences.add(draggable.empty() ? kDraggedSingleNotesHint : kSingleNotesLeftOutHint);
        }
        if (std::ranges::any_of(chordsToDrag, hasTooManyNotes, chordAt))
        {
            sentences.add(draggable.empty() ? kDraggedChordsWithTooManyNotesHint : kChordsWithTooManyNotesLeftOutHint);
        }
        return {.label = dragLabel(draggable, chordsToDrag), .text = sentences.joinIntoString(" ")};
    }

    [[nodiscard]] juce::String dragLabel(const std::vector<std::size_t>& draggable,
                                         const std::vector<std::size_t>& chordsToDrag) const
    {
        if (draggable.empty())
        {
            return chordsToDrag.size() == 1 ? names_[chordsToDrag.front()] : selectedCountLabel(chordsToDrag.size());
        }
        return draggable.size() == 1 ? names_[draggable.front()] : chordsLabel(draggable.size());
    }

    [[nodiscard]] ChipFace faceOf(const std::size_t chordIndex) const
    {
        return {.fit = chords_[chordIndex].text.fit, .name = names_[chordIndex], .numeral = numerals_[chordIndex]};
    }

    [[nodiscard]] std::optional<std::size_t> chipAt(const juce::Point<std::int32_t> point) const
    {
        for (std::size_t chordIndex = 0; chordIndex < chords_.size(); ++chordIndex)
        {
            if (chipAreas_[chordIndex].contains(point))
            {
                return chordIndex;
            }
        }
        return std::nullopt;
    }

    void drawNumberAndLine(juce::Graphics& g, const std::size_t chordIndex) const
    {
        const auto& palette = paletteOf(*this);
        const auto chip = chipAreas_[chordIndex];
        const auto number = juce::String(chordIndex + 1);
        const auto font = smallFont(*this);
        const auto numberArea =
            juce::Rectangle(chip.getX(), chip.getY() - numberHeightWithGap(), textWidth(font, number),
                            scaledToFont(*this, Metrics::kRecordedNumberHeight));
        g.setColour(palette.secondaryText);
        g.setFont(font);
        g.drawText(number, numberArea, juce::Justification::centredLeft, false);

        const bool lastInRow = chordIndex % columns_ == columns_ - 1;
        const auto lineEnd = chip.getRight() + (lastInRow ? 0 : scaledToFont(*this, Metrics::kRecordedLineOverhang));
        const auto lineStart = numberArea.getRight() + scaledToFont(*this, Metrics::kRecordedNumberLineGap);
        const auto pixels = pixelGridOf(g, *this);
        g.setColour(palette.popupOutline);
        g.fillRect(juce::Rectangle(
            static_cast<float>(lineStart),
            pixels.y(static_cast<float>(chip.getY() - scaledToFont(*this, Metrics::kRecordedLineOffset))),
            static_cast<float>(lineEnd - lineStart), pixels.size(Metrics::kOutlineWidth)));
    }

    void shapeTexts()
    {
        names_.clear();
        numerals_.clear();
        for (const auto& chord : chords_)
        {
            names_.push_back(textOf(chord.text.label));
            numerals_.emplace_back(chord.text.numeral, numeralFont(*this));
        }
    }

    void setHovered(const std::optional<std::size_t> chordIndex)
    {
        if (chordIndex == hovered_)
        {
            return;
        }
        hovered_ = chordIndex;
        repaint();
        showHint();
        if (panel_.callbacks_.onHoveredChordChange)
        {
            panel_.callbacks_.onHoveredChordChange();
        }
    }

    void showHint()
    {
        if (rectangleDrag_ && rectangleDrag_->rectangle)
        {
            setHint(*this, {.label = selectedCountLabel(selection_.size()), .text = kSelectionRectangleHint});
        }
        else if (!hovered_)
        {
            setHint(*this, {});
        }
        else if (selection_.isInMultiSelection(*hovered_))
        {
            const auto* const text =
                draggableAmong(selection_.indices()).empty() ? kNotDraggableMultipleHint : kMultipleSelectedHint;
            const auto* const menuHint = deleteEnabled_ ? kMultipleMenuHint : kMultipleMenuHintWhileRecording;
            setHint(*this,
                    {.label = selectedCountLabel(selection_.size()), .text = juce::String(text) + " " + menuHint});
        }
        else
        {
            const auto* const text = canBeAddedToSection(chords_[*hovered_]) ? kChordHint : kNotDraggableHint;
            const auto* const menuHint = deleteEnabled_ ? kMenuHint : kMenuHintWhileRecording;
            setHint(*this, {.label = names_[*hovered_], .text = juce::String(text) + " " + menuHint});
        }
    }

    void changeSelection(const std::function<void(ChordSelection&)>& change)
    {
        const auto before = selection_;
        change(selection_);
        if (selection_ == before)
        {
            return;
        }
        repaint();
        showHint();
        if (!selection_.empty() && panel_.callbacks_.onSelect)
        {
            panel_.callbacks_.onSelect();
        }
    }

    void showMenu()
    {
        auto menu = themedMenu(*this);
        menu.addItem(kDetectScaleItem, "Detect scale");
        menu.addItem(kDeleteItem, "Delete", deleteEnabled_);
        menu.showMenuAsync(juce::PopupMenu::Options(),
                           [safe = SafePointer(this)](const std::int32_t item)
                           {
                               if (safe == nullptr)
                               {
                                   return;
                               }
                               if (item == kDetectScaleItem)
                               {
                                   safe->detectScale();
                               }
                               else if (item == kDeleteItem)
                               {
                                   safe->deleteSelected();
                               }
                           });
    }

    void detectScale() const
    {
        if (!selection_.empty() && panel_.callbacks_.onDetectScale)
        {
            panel_.callbacks_.onDetectScale(selection_.indices());
        }
    }

    void deleteSelected()
    {
        if (!deleteEnabled_ || selection_.empty() || !panel_.callbacks_.onDelete)
        {
            return;
        }
        const auto selected = selection_.indices();
        selection_.clear();
        panel_.callbacks_.onDelete(selected);
    }

    RecordPanel& panel_;
    std::vector<RecordedChord> chords_;
    std::vector<juce::String> names_;
    std::vector<ShapedNumeral> numerals_;
    ChordSelection selection_;
    bool deleteEnabled_ = true;
    std::optional<std::size_t> hovered_;
    std::optional<std::size_t> pressed_;
    std::optional<std::size_t> chordToSelectOnRelease_;
    std::optional<RectangleDrag> rectangleDrag_;
    std::size_t columns_ = kMinRecordedChipColumns;
    std::vector<juce::Rectangle<std::int32_t>> chipAreas_;
};

RecordPanel::RecordPanel(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), list_(std::make_unique<ChipList>(*this))
{
    setUpPanelMenuButton(panelMenuButton_, WorkAreaPanel::Record, callbacks_.onPanelChange);
    addAndMakeVisible(panelMenuButton_);

    setHint(record_,
            {.label = "Record",
             .text = "Records what you play on a MIDI keyboard or guitar, or what the DAW sends to this track."});
    record_.onClick = callbacks_.onRecordClick;
    addAndMakeVisible(record_);

    setHint(clear_, {.label = "Clear", .text = "Remove everything recorded."});
    clear_.onClick = callbacks_.onClearClick;
    clear_.setEnabled(false);
    addAndMakeVisible(clear_);

    viewport_.setViewedComponent(list_.get(), false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    setMouseClickGrabsKeyboardFocus(false);
}

RecordPanel::~RecordPanel() = default;

void RecordPanel::setModel(Model model)
{
    const bool hasNewChords = model.chords.size() > list_->chordCount();
    record_.setToggleState(model.recording, juce::dontSendNotification);
    clear_.setEnabled(!model.chords.empty() && !model.recording);
    list_->setDeleteEnabled(!model.recording);
    list_->setChords(std::move(model.chords));
    if (hasNewChords && model.recording && !list_->isSelectingWithRectangle())
    {
        scrollToLastRow();
    }
    repaint();
}

void RecordPanel::scrollToLastRow()
{
    const auto row = list_->chipRowArea(list_->chordCount() - 1);
    const auto viewTop = viewport_.getViewPositionY();
    const auto viewHeight = viewport_.getViewHeight();
    if (row.getY() >= viewTop && row.getBottom() <= viewTop + viewHeight)
    {
        return;
    }
    viewport_.setViewPosition(0, row.getBottom() + scaledToFont(*this, Metrics::kRecordedListPadding) - viewHeight);
}

void RecordPanel::clearSelection()
{
    list_->clearSelection();
}

std::optional<std::size_t> RecordPanel::hoveredChordIndex() const
{
    return list_->hoveredChordIndex();
}

juce::Rectangle<std::int32_t> RecordPanel::headerArea() const
{
    return header_;
}

void RecordPanel::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintRaisedSurface(g, palette, header_.toFloat());
    paintHeaderButtonShadow(g, palette, panelMenuButton_.getBounds().toFloat());
    paintHeaderButtonShadow(g, palette, record_.getBounds().toFloat());
    if (list_->chordCount() == 0)
    {
        const auto content = viewport_.getBounds();
        g.setFont(textFont(*this));
        g.setColour(palette.secondaryText);
        g.drawText(kEmptyText,
                   content.withTrimmedTop(scaledToFont(*this, Metrics::kGap))
                       .withHeight(scaledToFont(*this, Metrics::kControlHeight)),
                   juce::Justification::centredLeft, true);
    }
}

void RecordPanel::resized()
{
    auto area = getLocalBounds();
    header_ = area.removeFromTop(scaledToFont(*this, Metrics::kScalesHeaderHeight));
    auto bar = header_.reduced(Metrics::kGutter, 0);
    bar = bar.withSizeKeepingCentre(bar.getWidth(), scaledToFont(*this, Metrics::kHeaderMenuButtonHeight));
    panelMenuButton_.setBounds(bar.removeFromLeft(panelMenuButton_.preferredWidth()));
    bar.removeFromLeft(scaledToFont(*this, Metrics::kHeaderMenuButtonGap));
    record_.setBounds(bar.removeFromLeft(scaledToFont(*this, Metrics::kRecordButtonSize)));
    clear_.setBounds(bar.removeFromRight(clear_.preferredWidth())
                         .withSizeKeepingCentre(clear_.preferredWidth(), scaledToFont(*this, Metrics::kControlHeight)));

    area.reduce(Metrics::kGutter, 0);
    setScrollAreaBounds(viewport_, area);
    list_->layOut();
}

void RecordPanel::lookAndFeelChanged()
{
    viewport_.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, paletteOf(*this).secondaryText);
    resized();
}

void RecordPanel::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

} // namespace guitarcomposer::plugin
