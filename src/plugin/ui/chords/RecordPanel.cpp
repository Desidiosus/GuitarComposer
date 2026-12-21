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
#include "plugin/ui/chords/SelectModifiers.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <array>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr auto kEmptyText = "Press record and play. Your chords and notes show up here.";
constexpr auto kSingleNoteHint = "Click to play and select it. Ctrl+click or Shift+click to select more.";
constexpr auto kChordHint = "Click to play and select it. Drag it onto the chords to add it. "
                            "Ctrl+click or Shift+click to select more.";
constexpr auto kMenuHint = "Right-click to delete it or detect the scale.";
constexpr auto kMenuHintWhileRecording = "Right-click to detect the scale.";
constexpr auto kDraggedChordHint = "Drop it to add it here. Drop it on a chord to replace that chord.";
constexpr auto kMultipleSelectedHint = "Ctrl+click to add or remove one.";
constexpr auto kMultipleMenuHint = "Right-click them to detect the scale, or press Delete to delete them.";
constexpr auto kMultipleMenuHintWhileRecording = "Right-click them to detect the scale.";
constexpr std::int32_t kDetectScaleItem = 1;
constexpr std::int32_t kDeleteItem = 2;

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
        selection_.clampTo(chords.size());
        if (!areSameChords(chords_, chords, selection_.indices()))
        {
            selection_.clear();
        }
        chords_ = std::move(chords);
        if (hovered_ && *hovered_ >= chords_.size())
        {
            hovered_.reset();
        }
        if (pressed_ && *pressed_ >= chords_.size())
        {
            pressed_.reset();
        }
        shapeTexts();
        layOut(getWidth());
        showHint();
    }

    void setDeleteEnabled(const bool enabled) { deleteEnabled_ = enabled; }

    void clearSelection()
    {
        changeSelection([](ChordSelection& selection) { selection.clear(); });
    }

    [[nodiscard]] std::size_t chordCount() const { return chords_.size(); }

    [[nodiscard]] std::optional<std::size_t> hoveredChordIndex() const { return hovered_; }

    void layOut(const std::int32_t width)
    {
        const auto gap = scaledToFont(*this, Metrics::kRecordedChipGap);
        const auto padding = scaledToFont(*this, Metrics::kRecordedListPadding);
        columns_ = recordedChipColumns(width, scaledToFont(*this, Metrics::kRecordedChipMinWidth), gap);
        const auto spans = layoutChipRow(columns_, columns_, width, gap);
        chipAreas_.clear();
        for (std::size_t chordIndex = 0; chordIndex < chords_.size(); ++chordIndex)
        {
            const auto row = static_cast<std::int32_t>(chordIndex / columns_);
            const auto& span = spans[chordIndex % columns_];
            chipAreas_.emplace_back(span.left, padding + numberHeightWithGap() + row * rowHeightWithGap(), span.width,
                                    scaledToFont(*this, Metrics::kScaleChipHeight));
        }
        const auto rows = static_cast<std::int32_t>((chords_.size() + columns_ - 1) / columns_);
        setSize(width, rows == 0
                           ? 0
                           : 2 * padding + rows * rowHeightWithGap() - scaledToFont(*this, Metrics::kRecordedRowGap));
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
        layOut(getWidth());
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
    }

    void mouseMove(const juce::MouseEvent& event) override { setHovered(chipAt(event.getPosition())); }

    void mouseExit(const juce::MouseEvent&) override { setHovered(std::nullopt); }

    void mouseDown(const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
        const auto chordIndex = chipAt(event.getPosition());
        if (!chordIndex)
        {
            clearSelection();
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
        changeSelection([&](ChordSelection& selection) { selection.select(*chordIndex, selectModeOf(event.mods)); });
        if (selection_.contains(*chordIndex) && panel_.callbacks_.onPlay)
        {
            panel_.callbacks_.onPlay(*chordIndex);
        }
        pressed_ = chordIndex;
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (!pressed_ || isSingleNote(chords_[*pressed_]) || !canStartChipDrag(*this, event))
        {
            return;
        }
        const auto chordIndex = *std::exchange(pressed_, std::nullopt);
        const auto& recorded = chords_[chordIndex];
        const auto chip = chipAreas_[chordIndex];
        const std::array faces{faceOf(chordIndex)};
        setHint(*this, {.label = names_[chordIndex], .text = kDraggedChordHint});
        startChipDrag(*this, {{.chord = recorded.chord, .text = recorded.text}}, faces, 0,
                      event.getMouseDownPosition() - chip.getPosition(), chip.getBottomRight() - chip.getPosition());
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        pressed_.reset();
        showHint();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
        {
            deleteSelected();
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
        if (!hovered_)
        {
            setHint(*this, {});
        }
        else if (selection_.isInMultiSelection(*hovered_))
        {
            const auto* const menuHint = deleteEnabled_ ? kMultipleMenuHint : kMultipleMenuHintWhileRecording;
            setHint(*this, {.label = juce::String(selection_.size()) + " selected",
                            .text = juce::String(kMultipleSelectedHint) + " " + menuHint});
        }
        else
        {
            const auto* const text = isSingleNote(chords_[*hovered_]) ? kSingleNoteHint : kChordHint;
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
    if (hasNewChords && model.recording)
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

void RecordPanel::mouseDown(const juce::MouseEvent& event)
{
    if (viewport_.getBounds().contains(event.getPosition()))
    {
        clearSelection();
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
    list_->layOut(viewport_.getWidth() - viewport_.getScrollBarThickness());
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
