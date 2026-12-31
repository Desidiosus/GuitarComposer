// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/SectionEditor.h"

#include "BinaryData.h"
#include "engine/progression/Repeat.h"
#include "engine/session/Moods.h"
#include "engine/text/Join.h"
#include "plugin/Utf8Text.h"
#include "plugin/chords/RepeatHint.h"
#include "plugin/ui/ContentArea.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordColours.h"
#include "plugin/ui/chords/NextChordPopup.h"
#include "plugin/ui/components/ToolbarLabel.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kGridLabel = "Grid";
constexpr auto kRoleLabel = "Role";
constexpr auto kMoodLabel = "Mood";
constexpr auto kRoleHint = "What part of the song this section is. It sets the tab's colour.";
const juce::String kMoodHint{std::format("Words for how this section should feel, up to {}.", session::kMaxMoods)};
constexpr std::int32_t kGridMenuWidth = 72;
constexpr std::int32_t kRoleButtonWidth = 130;

void placeLabelledFromRight(juce::Rectangle<std::int32_t>& toolbar, juce::Label& label, juce::Component& control,
                            const std::int32_t controlWidth)
{
    control.setBounds(toolbar.removeFromRight(controlWidth));
    toolbar.removeFromRight(Metrics::kGap);
    label.setBounds(toolbar.removeFromRight(textWidth(label.getFont(), label.getText())));
}

} // namespace

SectionEditor::SectionEditor(SectionTabs::Callbacks tabs, ChordRow::Callbacks row, RoleAndMoodCallbacks labels,
                             SectionDragButton::Callbacks drag, PlaybackButtons::Callbacks playback,
                             std::function<void(GridStep)> onGridChange, std::function<void(bool open)> onIdeasToggle,
                             std::function<void(std::vector<std::size_t> selected)> onRepeatClick)
    : tabs_(std::move(tabs)),
      ideas_("Ideas", WordButtonStyle::Raised, iconPath(BinaryData::lightbulb_2_svg, BinaryData::lightbulb_2_svgSize)),
      repeat_(kRepeatLabel, WordButtonStyle::Raised,
              iconPath(BinaryData::repeat_sign_svg, BinaryData::repeat_sign_svgSize)),
      roleLabel_(kRoleLabel, kRoleLabel), moodLabel_(kMoodLabel, kMoodLabel), mood_(std::move(labels.mood)),
      gridLabel_(kGridLabel, kGridLabel), drag_(std::move(drag)), playback_(std::move(playback)),
      row_(withEditorCallbacks(std::move(row))), onRepeatClick_(std::move(onRepeatClick))
{
    setUpToolbarLabel(roleLabel_);
    setUpToolbarLabel(moodLabel_);
    setUpToolbarLabel(gridLabel_);
    role_.onChange = std::move(labels.onRoleChange);
    const Hint roleHint{.label = kSectionsHintLabel, .text = kRoleHint};
    setHint(roleLabel_, roleHint);
    setHint(role_, roleHint);
    disableClickFocus(role_, TabStop::Keep);
    setHint(moodLabel_, {.label = kSectionsHintLabel, .text = kMoodHint});
    grid_.setItems({{.value = GridStep::Quarter, .label = "1/4"},
                    {.value = GridStep::Eighth, .label = "1/8"},
                    {.value = GridStep::Sixteenth, .label = "1/16"}});
    grid_.onChoose = std::move(onGridChange);
    const Hint gridHint{.label = kGridLabel, .text = "Sets the steps a chord's length snaps to."};
    setHint(gridLabel_, gridHint);
    setHint(grid_, gridHint);
    disableClickFocus(grid_, TabStop::Keep);

    ideas_.setClickingTogglesState(true);
    disableClickFocus(ideas_);
    ideas_.onClick = [this, onToggle = std::move(onIdeasToggle)]
    {
        if (onToggle)
        {
            onToggle(ideas_.getToggleState());
        }
    };
    setHint(ideas_, {.label = kNextChordIdeasLabel, .text = "Show ideas for the chord after the selected one."});

    // On a touch screen, another finger can press these buttons during a resize.
    mood_.onClick = [this]
    {
        if (!row_.isResizing())
        {
            mood_.openPopup();
        }
    };
    repeat_.onClick = [this]
    {
        if (!row_.isResizing())
        {
            pressRepeat();
        }
    };
    disableClickFocus(repeat_);
    showRepeat();

    viewport_.setViewedComponent(&row_, false);
    addAndMakeVisible(tabs_);
    addAndMakeVisible(ideas_);
    addAndMakeVisible(repeat_);
    addAndMakeVisible(roleLabel_);
    addAndMakeVisible(role_);
    addAndMakeVisible(moodLabel_);
    addAndMakeVisible(mood_);
    addAndMakeVisible(gridLabel_);
    addAndMakeVisible(grid_);
    addAndMakeVisible(drag_);
    addAndMakeVisible(playback_);
    addAndMakeVisible(viewport_);
    setMouseClickGrabsKeyboardFocus(false);
}

void SectionEditor::setModel(SectionTabsModel tabs, ChordRowModel row,
                             const std::optional<progression::SlotRange> slotsToSelect)
{
    role_.setValue(row.section.role);
    const juce::String moodText(text::joined(row.section.moods, ", "));
    mood_.setMoods(row.section.moods);
    mood_.setFieldHint({.label = moodText.isEmpty() ? juce::String(kSectionsHintLabel) : moodText, .text = kMoodHint});
    const bool otherSection = row.section.id != sectionId_;
    sectionId_ = row.section.id;
    if (otherSection)
    {
        mood_.closePopup();
    }
    tabs_.setModel(std::move(tabs));
    grid_.setValue(row.grid);
    const bool playable = session::hasChords(row.section);
    drag_.setCanDrag(playable);
    playback_.setCanPlay(playable);
    row_.setModel(std::move(row), slotsToSelect);
    showRepeat();
    resized();
    if (otherSection)
    {
        viewport_.setViewPositionProportionately(0.0, 0.0);
    }
}

void SectionEditor::setPlaying(const bool playing)
{
    playback_.setPlaying(playing);
    if (playing != playing_)
    {
        playing_ = playing;
        row_.setPlaying(playing);
        showRepeat();
    }
}

void SectionEditor::setLoopEnabled(const bool enabled)
{
    playback_.setLoopEnabled(enabled);
}

ChordRow::Callbacks SectionEditor::withEditorCallbacks(ChordRow::Callbacks row)
{
    row.onSelectionChange = [this, onRowSelectionChange = std::move(row.onSelectionChange)]
    {
        showRepeat();
        if (onRowSelectionChange)
        {
            onRowSelectionChange();
        }
    };
    row.onSelectionRectangleChange = [this] { repaint(rectangleDragArea()); };
    row.isRepeatEnabled = [this] { return isRepeatEnabled(); };
    row.onRepeatClick = [this] { pressRepeat(); };
    return row;
}

bool SectionEditor::isRepeatEnabled() const
{
    return progression::canChangeRepeat(row_.model().section) && !playing_;
}

void SectionEditor::pressRepeat()
{
    onRepeatClick_(row_.selectedSlots());
}

void SectionEditor::showRepeat()
{
    const auto& model = row_.model();
    const bool hasRepeat = model.section.repeat.has_value();
    const auto selected = row_.selectedSlots();
    repeat_.setToggleState(hasRepeat, juce::dontSendNotification);
    repeat_.setEnabled(isRepeatEnabled());
    setHint(repeat_, {.label = kRepeatLabel,
                      .text = textOf(repeatHint(model.section, model.songMeter, selected, model.slotTexts, playing_))});
}

void SectionEditor::setPlayhead(const std::optional<double> writtenBeats)
{
    row_.setPlayhead(writtenBeats);
}

void SectionEditor::setIdeasOpen(const bool open)
{
    ideas_.setToggleState(open, juce::dontSendNotification);
}

void SectionEditor::finishTyping()
{
    row_.finishTyping();
}

bool SectionEditor::openRepeatCount()
{
    return row_.openRepeatCount();
}

void SectionEditor::clearSelection()
{
    row_.clearSelection();
}

bool SectionEditor::hasSelection() const
{
    return !row_.selectedSlots().empty();
}

std::optional<progression::Chord> SectionEditor::hoveredChord() const
{
    return row_.hoveredChord();
}

void SectionEditor::selectAndScrollTo(const std::size_t slot)
{
    row_.selectAndScrollTo({.first = slot, .count = 1});
}

void SectionEditor::setEditingChord(const bool editing)
{
    row_.setEditingChord(editing);
    ideas_.setEnabled(!editing);
}

std::int32_t SectionEditor::toolbarHeight() const
{
    return scaledToFont(*this, Metrics::kControlHeight);
}

std::int32_t SectionEditor::scrollBarThickness() const
{
    return scaledToFont(*this, Metrics::kScrollBarThickness);
}

std::int32_t SectionEditor::preferredHeight() const
{
    return tabs_.preferredHeight() + 2 * Metrics::kGutter + toolbarHeight() + Metrics::kGap + row_.preferredHeight() +
           scrollBarThickness();
}

std::int32_t SectionEditor::spaceAboveTabs() const
{
    return tabs_.spaceAboveTabs();
}

juce::Rectangle<std::int32_t> SectionEditor::panelArea() const
{
    return getLocalBounds().withTrimmedTop(tabs_.preferredHeight());
}

void SectionEditor::paint(juce::Graphics& g)
{
    paintRaisedSurface(g, paletteOf(*this), panelArea().toFloat());
}

juce::Rectangle<std::int32_t> SectionEditor::rectangleDragArea() const
{
    return viewport_.getBounds().withBottom(getHeight());
}

void SectionEditor::paintOverChildren(juce::Graphics& g)
{
    const auto rectangle = row_.selectionRectangle();
    if (!rectangle)
    {
        return;
    }
    g.reduceClipRegion(rectangleDragArea());
    const auto limits = getLocalArea(&row_, row_.getLocalBounds()).withBottom(getHeight());
    const auto area = getLocalArea(&row_, *rectangle).getIntersection(limits);
    paintSelectionRectangle(g, paletteOf(*this), area.toFloat(), pixelGridOf(g, *this));
}

void SectionEditor::mouseDown(const juce::MouseEvent& event)
{
    const auto rowEvent = event.getEventRelativeTo(&row_);
    if (rowEvent.y >= row_.getHeight())
    {
        row_.mouseDown(rowEvent);
    }
}

void SectionEditor::mouseDrag(const juce::MouseEvent& event)
{
    row_.mouseDrag(event.getEventRelativeTo(&row_));
}

void SectionEditor::mouseUp(const juce::MouseEvent& event)
{
    row_.mouseUp(event.getEventRelativeTo(&row_));
}

void SectionEditor::lookAndFeelChanged()
{
    for (auto* label : {&roleLabel_, &moodLabel_, &gridLabel_})
    {
        updateToolbarLabelLook(*label);
    }
}

void SectionEditor::resized()
{
    tabs_.setBounds(getLocalBounds()
                        .removeFromTop(tabs_.preferredHeight() + Metrics::kOpenTabOverlap)
                        .reduced(Metrics::kGutter, 0));
    viewport_.setScrollBarThickness(scrollBarThickness());
    const auto panel = panelArea();
    auto area = sectionPanelContentArea(panel);
    auto toolbar = area.removeFromTop(toolbarHeight());
    playback_.setBounds(toolbar.withWidth(PlaybackButtons::preferredWidth(toolbar.getHeight()))
                            .withX(panel.getX() + Metrics::kPanelEdgeInset));
    toolbar.setLeft(playback_.getRight() + Metrics::kToolbarGap);
    ideas_.setBounds(toolbar.removeFromLeft(ideas_.preferredWidth()));
    toolbar.removeFromLeft(Metrics::kToolbarGap);
    repeat_.setBounds(toolbar.removeFromLeft(repeat_.preferredWidth()));
    toolbar.removeFromLeft(Metrics::kToolbarGap);
    drag_.setBounds(toolbar.removeFromRight(drag_.preferredWidth()));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    placeLabelledFromRight(toolbar, gridLabel_, grid_, scaledToFont(*this, kGridMenuWidth));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    placeLabelledFromRight(toolbar, roleLabel_, role_, scaledToFont(*this, kRoleButtonWidth));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    placeLabelledFromRight(toolbar, moodLabel_, mood_, std::min(mood_.preferredWidth(), toolbar.getWidth()));
    area.removeFromTop(Metrics::kGap);
    viewport_.setBounds(area);
    row_.setVisibleWidth(area.getWidth());
}

} // namespace guitarcomposer::plugin
