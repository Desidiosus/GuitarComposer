// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/SectionEditor.h"

#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kGridLabel = "Grid";
constexpr std::int32_t kGridMenuWidth = 72;

} // namespace

SectionEditor::SectionEditor(SectionTabs::Callbacks tabs, ChordRow::Callbacks row,
                             std::function<void(GridStep)> gridChosen)
    : tabs_(std::move(tabs)), gridLabel_(kGridLabel, kGridLabel), row_(std::move(row))
{
    gridLabel_.setBorderSize({});
    gridLabel_.setJustificationType(juce::Justification::centredRight);
    grid_.setItems({{.value = GridStep::Quarter, .label = "1/4"},
                    {.value = GridStep::Eighth, .label = "1/8"},
                    {.value = GridStep::Sixteenth, .label = "1/16"}});
    grid_.onChoose = std::move(gridChosen);
    const Hint gridHint{.label = kGridLabel, .text = "Sets the steps a chord's length snaps to."};
    setHint(gridLabel_, gridHint);
    setHint(grid_, gridHint);

    viewport_.setViewedComponent(&row_, false);
    viewport_.setScrollBarsShown(false, true);
    addAndMakeVisible(tabs_);
    addAndMakeVisible(gridLabel_);
    addAndMakeVisible(grid_);
    addAndMakeVisible(viewport_);
}

void SectionEditor::setModel(SectionTabsModel tabs, ChordRowModel row)
{
    const bool otherSection = row.section.id != shownSection_;
    shownSection_ = row.section.id;
    tabs_.setModel(std::move(tabs));
    grid_.setValue(row.grid);
    row_.setModel(std::move(row));
    if (otherSection)
    {
        viewport_.setViewPositionProportionately(0.0, 0.0);
    }
}

void SectionEditor::finishTyping()
{
    row_.finishTyping();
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

juce::Rectangle<std::int32_t> SectionEditor::panelArea() const
{
    return getLocalBounds().withTrimmedTop(tabs_.preferredHeight());
}

void SectionEditor::paint(juce::Graphics& g)
{
    const auto area = panelArea().toFloat();
    g.setColour(paletteOf(*this).sectionPanel);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);
}

void SectionEditor::lookAndFeelChanged()
{
    gridLabel_.setFont(textFont(*this));
    resized();
}

void SectionEditor::resized()
{
    tabs_.setBounds(getLocalBounds().removeFromTop(tabs_.preferredHeight()).reduced(Metrics::kGutter, 0));
    viewport_.setScrollBarThickness(scrollBarThickness());
    auto area = panelArea().reduced(Metrics::kGutter);
    auto toolbar = area.removeFromTop(toolbarHeight());
    grid_.setBounds(toolbar.removeFromRight(widthForFont(*this, kGridMenuWidth)));
    toolbar.removeFromRight(Metrics::kGap);
    gridLabel_.setBounds(toolbar.removeFromRight(textWidth(gridLabel_.getFont(), kGridLabel)));
    area.removeFromTop(Metrics::kGap);
    viewport_.setBounds(area);
    row_.setVisibleWidth(area.getWidth());
}

} // namespace guitarcomposer::plugin
