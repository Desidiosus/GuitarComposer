// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/SectionEditor.h"

#include "BinaryData.h"
#include "engine/sketch/Moods.h"
#include "engine/text/Join.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/NextChordPopup.h"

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
const juce::String kMoodHint{std::format("Words for how this section should feel, up to {}.", sketch::kMaxMoods)};
constexpr std::int32_t kGridMenuWidth = 72;
constexpr std::int32_t kRoleButtonWidth = 130;

void setUpLabel(juce::Label& label)
{
    label.setBorderSize({});
    label.setJustificationType(juce::Justification::centredRight);
}

void placeLabelledFromRight(juce::Rectangle<std::int32_t>& toolbar, juce::Label& label, juce::Component& control,
                            const std::int32_t controlWidth)
{
    control.setBounds(toolbar.removeFromRight(controlWidth));
    toolbar.removeFromRight(Metrics::kGap);
    label.setBounds(toolbar.removeFromRight(textWidth(label.getFont(), label.getText())));
}

} // namespace

SectionEditor::SectionEditor(SectionTabs::Callbacks tabs, ChordRow::Callbacks row, LabelCallbacks labels,
                             SectionDragButton::Callbacks drag, PlaybackButtons::Callbacks playback,
                             std::function<void(GridStep)> gridChosen, std::function<void(bool open)> ideasToggled)
    : tabs_(std::move(tabs)),
      ideas_("Ideas", WordButtonStyle::Raised, iconPath(BinaryData::lightbulb_2_svg, BinaryData::lightbulb_2_svgSize)),
      roleLabel_(kRoleLabel, kRoleLabel), moodLabel_(kMoodLabel, kMoodLabel), mood_(std::move(labels.mood)),
      gridLabel_(kGridLabel, kGridLabel), drag_(std::move(drag)), playback_(std::move(playback)), row_(std::move(row))
{
    setUpLabel(roleLabel_);
    setUpLabel(moodLabel_);
    setUpLabel(gridLabel_);
    role_.onChange = std::move(labels.roleChosen);
    const Hint roleHint{.label = kSectionsHintLabel, .text = kRoleHint};
    setHint(roleLabel_, roleHint);
    setHint(role_, roleHint);
    setHint(moodLabel_, {.label = kSectionsHintLabel, .text = kMoodHint});
    grid_.setItems({{.value = GridStep::Quarter, .label = "1/4"},
                    {.value = GridStep::Eighth, .label = "1/8"},
                    {.value = GridStep::Sixteenth, .label = "1/16"}});
    grid_.onChoose = std::move(gridChosen);
    const Hint gridHint{.label = kGridLabel, .text = "Sets the steps a chord's length snaps to."};
    setHint(gridLabel_, gridHint);
    setHint(grid_, gridHint);

    ideas_.setClickingTogglesState(true);
    leaveFocusAlone(ideas_);
    ideas_.onClick = [this, toggled = std::move(ideasToggled)]
    {
        if (toggled)
        {
            toggled(ideas_.getToggleState());
        }
    };
    setHint(ideas_, {.label = kNextChordIdeasLabel, .text = "Show ideas for the chord after the selected one."});

    dragStatus_.setBorderSize({});
    dragStatus_.setJustificationType(juce::Justification::centredLeft);
    drag_.onStatus = [this](const juce::String& status) { dragStatus_.setText(status, juce::dontSendNotification); };

    viewport_.setViewedComponent(&row_, false);
    addAndMakeVisible(tabs_);
    addAndMakeVisible(ideas_);
    addAndMakeVisible(roleLabel_);
    addAndMakeVisible(role_);
    addAndMakeVisible(moodLabel_);
    addAndMakeVisible(mood_);
    addAndMakeVisible(gridLabel_);
    addAndMakeVisible(grid_);
    addAndMakeVisible(drag_);
    addAndMakeVisible(playback_);
    addAndMakeVisible(dragStatus_);
    addAndMakeVisible(viewport_);
}

void SectionEditor::setModel(SectionTabsModel tabs, ChordRowModel row)
{
    role_.setValue(row.section.role);
    const juce::String moodText(text::joined(row.section.moods, ", "));
    mood_.setMoods(row.section.moods);
    setHint(mood_, {.label = moodText.isEmpty() ? juce::String(kSectionsHintLabel) : moodText, .text = kMoodHint});
    const bool otherSection = row.section.id != shownSection_;
    shownSection_ = row.section.id;
    if (otherSection)
    {
        mood_.close();
    }
    tabs_.setModel(std::move(tabs));
    grid_.setValue(row.grid);
    const bool playable = sketch::hasChords(row.section);
    drag_.setCanDrag(playable);
    playback_.setCanPlay(playable);
    row_.setModel(std::move(row));
    resized();
    if (otherSection)
    {
        viewport_.setViewPositionProportionately(0.0, 0.0);
    }
}

void SectionEditor::showPlayback(const bool playing, const bool loop)
{
    playback_.show(playing, loop);
}

void SectionEditor::showPlayhead(const std::optional<double> writtenBeats)
{
    row_.showPlayhead(writtenBeats);
}

void SectionEditor::showIdeasOpen(const bool open)
{
    ideas_.setToggleState(open, juce::dontSendNotification);
}

void SectionEditor::finishTyping()
{
    row_.finishTyping();
}

void SectionEditor::selectAndShow(const std::size_t slot)
{
    row_.selectAndShow(slot);
}

std::int32_t SectionEditor::toolbarHeight() const
{
    return widthForFont(*this, Metrics::kControlHeight);
}

std::int32_t SectionEditor::scrollBarThickness() const
{
    return widthForFont(*this, Metrics::kScrollBarThickness);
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
    paintRaisedBar(g, paletteOf(*this), panelArea().toFloat());
}

void SectionEditor::lookAndFeelChanged()
{
    for (auto* label : {&roleLabel_, &moodLabel_, &gridLabel_, &dragStatus_})
    {
        label->setFont(textFont(*this));
    }
    dragStatus_.setColour(juce::Label::textColourId, paletteOf(*this).parchment);
    resized();
}

void SectionEditor::resized()
{
    tabs_.setBounds(getLocalBounds()
                        .removeFromTop(tabs_.preferredHeight() + Metrics::kOpenSectionTabOverlap)
                        .reduced(Metrics::kGutter, 0));
    viewport_.setScrollBarThickness(scrollBarThickness());
    const auto panel = panelArea();
    auto area = panel.reduced(Metrics::kGutter);
    auto toolbar = area.removeFromTop(toolbarHeight());
    playback_.setBounds(toolbar.withWidth(PlaybackButtons::preferredWidth(toolbar.getHeight()))
                            .withX(panel.getX() + Metrics::kEdgeTileInset));
    toolbar.setLeft(playback_.getRight() + Metrics::kToolbarGap);
    ideas_.setBounds(toolbar.removeFromLeft(ideas_.preferredWidth()));
    toolbar.removeFromLeft(Metrics::kToolbarGap);
    drag_.setBounds(toolbar.removeFromRight(drag_.preferredWidth()));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    placeLabelledFromRight(toolbar, gridLabel_, grid_, widthForFont(*this, kGridMenuWidth));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    placeLabelledFromRight(toolbar, roleLabel_, role_, widthForFont(*this, kRoleButtonWidth));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    placeLabelledFromRight(toolbar, moodLabel_, mood_, std::min(mood_.preferredWidth(), toolbar.getWidth()));
    toolbar.removeFromRight(Metrics::kToolbarGap);
    dragStatus_.setBounds(toolbar);
    area.removeFromTop(Metrics::kGap);
    viewport_.setBounds(area);
    row_.setVisibleWidth(area.getWidth());
}

} // namespace guitarcomposer::plugin
