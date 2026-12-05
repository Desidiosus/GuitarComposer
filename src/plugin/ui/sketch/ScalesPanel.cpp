// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ScalesPanel.h"

#include "BinaryData.h"
#include "engine/theory/Constants.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/sketch/ScaleText.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/WordButton.h"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kTitle = "Scales";
constexpr auto kAnyLabel = "Any";
constexpr auto kRootLabel = "Root";
constexpr auto kFamilyLabel = "Family";
constexpr auto kNoScalesText = "No scales match. Try another search or fewer filters.";
const juce::String kDetectLabel = textOf("Detect from\xe2\x80\xa6");

constexpr std::int32_t kSearchWidth = 240;
constexpr std::int32_t kRootMenuWidth = 72;
constexpr std::int32_t kFamilyMenuWidth = 150;
constexpr std::int32_t kTitleGap = 20;
constexpr std::int32_t kLabelGap = 14;
constexpr float kScaleColumnShare = 0.28f;
constexpr float kFitColumnShare = 0.14f;
constexpr float kModeColumnShare = 0.2f;
constexpr std::int32_t kBrightnessBarWidth = 60;
constexpr std::int32_t kBrightnessBarHeight = 6;
constexpr std::int32_t kBrightnessMarkWidth = 3;
constexpr std::int32_t kBrightnessMarkHeight = 12;
constexpr float kBrightnessMarkCornerRadius = 1.0f;
constexpr double kDarkest = -1.0;
constexpr double kBrightest = 1.0;
constexpr float kPlayIconScale = 0.95f;
constexpr std::int32_t kHeaderLineThickness = 1;

bool hasAnyChoice(const DetectChoices& detect)
{
    return detect.current || detect.selected || detect.all;
}

std::int32_t menuIdOf(const DetectSource source)
{
    return static_cast<std::int32_t>(source) + 1;
}

DetectSource sourceOfMenuId(const std::int32_t id)
{
    return static_cast<DetectSource>(id - 1);
}

std::vector<ValueMenu<std::optional<std::int32_t>>::Entry> rootEntries()
{
    std::vector<ValueMenu<std::optional<std::int32_t>>::Entry> entries{{.value = std::nullopt, .label = kAnyLabel}};
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        entries.push_back(
            {.value = pitchClass,
             .label = textOf(noteLabel(pitchClass, std::nullopt, {.accidentals = theory::Accidentals::Unicode}))});
    }
    return entries;
}

std::vector<ValueMenu<std::string>::Entry> familyEntries(const theory::Catalogue& catalogue)
{
    std::vector<ValueMenu<std::string>::Entry> entries{{.value = {}, .label = kAnyLabel}};
    for (auto& family : catalogue.scaleFamilies())
    {
        auto label = textOf(familyLabel(family));
        entries.push_back({.value = std::move(family), .label = std::move(label)});
    }
    return entries;
}

std::int32_t columnWidth(const std::int32_t width, const float share)
{
    return juce::roundToInt(static_cast<float>(width) * share);
}

} // namespace

ScalesPanel::ScalesPanel(Callbacks callbacks, const theory::Catalogue& catalogue)
    : callbacks_(std::move(callbacks)), playIcon_(iconPath(BinaryData::play_arrow_svg, BinaryData::play_arrow_svgSize))
{
    addAndMakeVisible(search_);

    root_.setItems(rootEntries());
    root_.setValue(filters_.root);
    root_.onChoose = [this](const std::optional<std::int32_t>& root)
    {
        filters_.root = root;
        notifyFilters();
    };
    setHint(root_, {.label = kRootLabel, .text = "Show scales that start on this note."});
    addAndMakeVisible(root_);

    family_.setItems(familyEntries(catalogue));
    family_.setValue(filters_.family);
    family_.onChoose = [this](const std::string& family)
    {
        filters_.family = family;
        notifyFilters();
    };
    setHint(family_, {.label = kFamilyLabel, .text = "Show one family of scales, like the major modes."});
    addAndMakeVisible(family_);

    detect_.setButtonText(kDetectLabel);
    leaveFocusAlone(detect_);
    detect_.onClick = [this] { showDetectMenu(); };
    setHint(detect_, {.label = "Scale", .text = "Work out the scale from the chords in one or more sections."});
    addAndMakeVisible(detect_);

    list_.setModel(this);
    list_.setOutlineThickness(0);
    list_.setWantsKeyboardFocus(false);
    list_.setMouseClickGrabsKeyboardFocus(false);
    setHint(list_, {.label = "Scales", .text = "Click a scale to use it for the song. The play button plays it."});
    addAndMakeVisible(list_);
    setMouseClickGrabsKeyboardFocus(false);
}

void ScalesPanel::setModel(Model model)
{
    model_ = std::move(model);
    currentRow_ = findCurrentRow();
    detect_.setEnabled(hasAnyChoice(model_.detect));
    list_.updateContent();
    list_.getViewport()->setViewPosition(0, 0);
    list_.repaint();
    repaint(rankingArea_);
}

void ScalesPanel::setStatus(std::optional<theory::Scale> current, std::string ranking, const DetectChoices detect)
{
    if (current != model_.current)
    {
        model_.current = std::move(current);
        currentRow_ = findCurrentRow();
        list_.repaint();
    }
    model_.detect = detect;
    detect_.setEnabled(hasAnyChoice(detect));
    if (ranking != model_.ranking)
    {
        model_.ranking = std::move(ranking);
        repaint(rankingArea_);
    }
}

void ScalesPanel::showDetectMenu()
{
    auto menu = themedMenu(*this);
    menu.addItem(menuIdOf(DetectSource::Current), "Current section", model_.detect.current);
    menu.addItem(menuIdOf(DetectSource::Selected), "Selected sections", model_.detect.selected);
    menu.addItem(menuIdOf(DetectSource::All), "All sections", model_.detect.all);
    detect_.setToggleState(true, juce::dontSendNotification);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&detect_),
                       [safe = SafePointer(this)](const std::int32_t chosen)
                       {
                           if (safe == nullptr)
                           {
                               return;
                           }
                           safe->detect_.setToggleState(false, juce::dontSendNotification);
                           if (chosen == 0 || !safe->callbacks_.detect)
                           {
                               return;
                           }
                           safe->callbacks_.detect(sourceOfMenuId(chosen));
                       });
}

void ScalesPanel::scrollToCurrentScale()
{
    if (currentRow_)
    {
        list_.scrollToEnsureRowIsOnscreen(*currentRow_);
    }
}

void ScalesPanel::notifyFilters() const
{
    if (callbacks_.filtersChanged)
    {
        callbacks_.filtersChanged(filters_);
    }
}

std::optional<std::int32_t> ScalesPanel::findCurrentRow() const
{
    if (!model_.current)
    {
        return std::nullopt;
    }
    const auto found = std::ranges::find(model_.rows, *model_.current, &ScaleRow::scale);
    if (found == model_.rows.end())
    {
        return std::nullopt;
    }
    return static_cast<std::int32_t>(found - model_.rows.begin());
}

ScalesPanel::Columns ScalesPanel::columnsIn(juce::Rectangle<std::int32_t> area) const
{
    const auto width = header_.getWidth();
    Columns columns;
    columns.play = area.removeFromLeft(widthForFont(*this, Metrics::kSmallButtonSize));
    columns.scale = area.removeFromLeft(columnWidth(width, kScaleColumnShare));
    columns.notesFit = area.removeFromLeft(columnWidth(width, kFitColumnShare));
    columns.chordsFit = area.removeFromLeft(columnWidth(width, kFitColumnShare));
    columns.mode = area.removeFromLeft(columnWidth(width, kModeColumnShare));
    columns.brightness = area;
    return columns;
}

std::int32_t ScalesPanel::rowWidth() const
{
    return list_.getWidth() - list_.getViewport()->getScrollBarThickness();
}

const ScaleRow* ScalesPanel::rowAt(const std::int32_t row) const
{
    if (row < 0 || std::cmp_greater_equal(row, model_.rows.size()))
    {
        return nullptr;
    }
    return &model_.rows[static_cast<std::size_t>(row)];
}

std::int32_t ScalesPanel::getNumRows()
{
    return static_cast<std::int32_t>(model_.rows.size());
}

void ScalesPanel::paintListBoxItem(const std::int32_t row, juce::Graphics& g, std::int32_t, const std::int32_t height,
                                   bool)
{
    const auto* scaleRow = rowAt(row);
    if (scaleRow == nullptr)
    {
        return;
    }
    const auto& palette = paletteOf(*this);
    const bool isCurrent = currentRow_ == row;
    const auto area = juce::Rectangle(rowWidth(), height);
    if (isCurrent)
    {
        paintCurrentRowBackground(g, palette, area.toFloat());
    }
    else if (row % 2 == 1)
    {
        g.setColour(palette.rowStripe);
        g.fillRect(area);
    }

    const auto [play, scale, notesFit, chordsFit, mode, brightness] = columnsIn(area);
    const auto textColour = isCurrent ? palette.onSelectedRow : palette.bone;
    g.setColour(isCurrent ? palette.onSelectedRow : palette.parchment);
    const auto iconSize = static_cast<float>(play.getWidth()) * kPlayIconScale;
    fillIcon(g, playIcon_, play.toFloat().withSizeKeepingCentre(iconSize, iconSize));

    g.setFont(textFont(*this));
    g.setColour(textColour);
    drawInColumn(g, textOf(scaleRow->name), scale);
    drawInColumn(g, textOf(scaleRow->notesFit), notesFit);
    drawInColumn(g, textOf(scaleRow->chordsFit), chordsFit);
    drawInColumn(g, textOf(scaleRow->mode), mode);
    paintBrightness(g, brightness, scaleRow->brightness, isCurrent);
}

void ScalesPanel::paintCurrentRowBackground(juce::Graphics& g, const Palette& palette,
                                            const juce::Rectangle<float> area) const
{
    g.setColour(palette.selectedRow);
    g.fillRoundedRectangle(area, Metrics::kControlRadius);
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(
        area.withWidth(static_cast<float>(widthForFont(*this, Metrics::kSelectedRowBarWidth))).toNearestInt());
    g.setColour(palette.selectedRowBar);
    g.fillRoundedRectangle(area, Metrics::kControlRadius);
}

void ScalesPanel::drawInColumn(const juce::Graphics& g, const juce::String& text,
                               const juce::Rectangle<std::int32_t> column) const
{
    g.drawText(text, column.reduced(widthForFont(*this, Metrics::kGap), 0), juce::Justification::centredLeft, true);
}

void ScalesPanel::paintBrightness(juce::Graphics& g, const juce::Rectangle<std::int32_t> column,
                                  const double brightness, const bool isCurrent) const
{
    const auto& palette = paletteOf(*this);
    const auto barWidth = static_cast<float>(std::min(widthForFont(*this, kBrightnessBarWidth), column.getWidth()));
    const auto barHeight = static_cast<float>(widthForFont(*this, kBrightnessBarHeight));
    const auto bar = column.toFloat()
                         .withTrimmedLeft(static_cast<float>(widthForFont(*this, Metrics::kGap)))
                         .withWidth(barWidth)
                         .withSizeKeepingCentre(barWidth, barHeight);
    g.setColour(isCurrent ? palette.selectedRowTrack : palette.outline);
    g.fillRoundedRectangle(bar, barHeight / 2.0f);

    const auto share = static_cast<float>(std::clamp((brightness - kDarkest) / (kBrightest - kDarkest), 0.0, 1.0));
    const auto markWidth = static_cast<float>(widthForFont(*this, kBrightnessMarkWidth));
    const auto markHeight = static_cast<float>(widthForFont(*this, kBrightnessMarkHeight));
    const auto markX = bar.getX() + share * (bar.getWidth() - markWidth);
    g.setColour(isCurrent ? palette.onSelectedRow : palette.bone);
    g.fillRoundedRectangle(juce::Rectangle(markX, bar.getCentreY() - markHeight / 2.0f, markWidth, markHeight),
                           kBrightnessMarkCornerRadius);
}

void ScalesPanel::listBoxItemClicked(const std::int32_t row, const juce::MouseEvent& event)
{
    const auto* scaleRow = rowAt(row);
    if (scaleRow == nullptr || event.mods.isPopupMenu())
    {
        return;
    }
    // Picking can commit typing, which re-ranks the rows, so the callback gets a copy.
    const auto scale = scaleRow->scale;
    const auto rowArea = juce::Rectangle(rowWidth(), list_.getRowHeight());
    const bool onPlay = event.x < columnsIn(rowArea).play.getRight();
    if (const auto& callback = onPlay ? callbacks_.auditioned : callbacks_.picked)
    {
        callback(scale);
    }
}

void ScalesPanel::lookAndFeelChanged()
{
    list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list_.setRowHeight(widthForFont(*this, Metrics::kControlHeight));
    list_.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, paletteOf(*this).parchment);
    resized();
}

void ScalesPanel::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

juce::Rectangle<std::int32_t> ScalesPanel::barArea() const
{
    return bar_;
}

void ScalesPanel::resized()
{
    auto area = getLocalBounds();
    bar_ = area.removeFromTop(widthForFont(*this, Metrics::kScalesBarHeight));
    layOutBar(bar_.reduced(Metrics::kGutter, 0));
    area.reduce(Metrics::kGutter, 0);
    header_ = area.removeFromTop(widthForFont(*this, Metrics::kColumnHeaderHeight));
    // The thumb is centred in its band, so the band reaches a gap past the content to put the thumb at its edge.
    const auto gap = widthForFont(*this, Metrics::kGap);
    list_.setBounds(area.withTrimmedRight(-gap));
    list_.getViewport()->setScrollBarThickness(widthForFont(*this, Metrics::kScrollThumbThickness) + 2 * gap);
}

void ScalesPanel::layOutBar(const juce::Rectangle<std::int32_t> content)
{
    const auto gap = widthForFont(*this, Metrics::kGap);
    auto row = content.withSizeKeepingCentre(content.getWidth(), widthForFont(*this, Metrics::kControlHeight));
    title_ = row.removeFromLeft(textWidth(titleFont(*this), kTitle));
    row.removeFromLeft(widthForFont(*this, kTitleGap));
    search_.setBounds(row.removeFromLeft(widthForFont(*this, kSearchWidth)));
    const auto placeLabelled = [&](juce::Rectangle<std::int32_t>& label, const juce::String& text, Component& menu,
                                   const std::int32_t menuWidth)
    {
        row.removeFromLeft(widthForFont(*this, kLabelGap));
        label = row.removeFromLeft(textWidth(textFont(*this), text) + gap);
        menu.setBounds(row.removeFromLeft(widthForFont(*this, menuWidth)));
    };
    placeLabelled(rootLabel_, kRootLabel, root_, kRootMenuWidth);
    placeLabelled(familyLabel_, kFamilyLabel, family_, kFamilyMenuWidth);
    detect_.setBounds(row.removeFromRight(wordButtonWidth(*this, WordButtonStyle::Raised, kDetectLabel)));
    row.removeFromRight(gap);
    row.removeFromLeft(widthForFont(*this, kLabelGap));
    rankingArea_ = row;
}

void ScalesPanel::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintRaisedBar(g, palette, bar_.toFloat());
    drawTitle(g, *this, kTitle, title_);
    g.setFont(textFont(*this));
    g.setColour(palette.parchment);
    g.drawText(kRootLabel, rootLabel_, juce::Justification::centredLeft, false);
    g.drawText(kFamilyLabel, familyLabel_, juce::Justification::centredLeft, false);
    g.drawText(textOf(model_.ranking), rankingArea_, juce::Justification::centredRight, true);

    g.setFont(smallFont(*this));
    const auto headings = header_.withWidth(rowWidth());
    const auto columns = columnsIn(headings);
    drawInColumn(g, "Scale", columns.scale);
    drawInColumn(g, "Notes that fit", columns.notesFit);
    drawInColumn(g, "Chords that fit", columns.chordsFit);
    drawInColumn(g, "Mode", columns.mode);
    drawInColumn(g, textOf("Dark \xe2\x80\x93 bright"), columns.brightness);

    g.setColour(palette.outline);
    g.fillRect(headings.withTop(headings.getBottom() - kHeaderLineThickness));

    if (model_.rows.empty())
    {
        paintNoScalesText(g);
    }
}

void ScalesPanel::paintNoScalesText(juce::Graphics& g) const
{
    const auto firstRow = list_.getBounds().withWidth(rowWidth()).withHeight(list_.getRowHeight());
    const auto scaleColumn = columnsIn(firstRow).scale;
    g.setFont(textFont(*this));
    g.setColour(paletteOf(*this).parchment);
    drawInColumn(g, kNoScalesText, scaleColumn.withRight(firstRow.getRight()));
}

} // namespace guitarcomposer::plugin
