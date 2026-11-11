// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordRowView.h"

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

ChordRowView::ChordRowView(ChordRow::Callbacks callbacks, std::function<void(GridStep)> gridChosen)
    : gridLabel_(kGridLabel, kGridLabel), row_(std::move(callbacks))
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
    addAndMakeVisible(gridLabel_);
    addAndMakeVisible(grid_);
    addAndMakeVisible(viewport_);
}

void ChordRowView::setModel(ChordRowModel model)
{
    grid_.setValue(model.grid);
    row_.setModel(std::move(model));
}

std::int32_t ChordRowView::toolbarHeight() const
{
    return widthForFont(*this, Metrics::kControlHeight);
}

std::int32_t ChordRowView::scrollBarThickness() const
{
    return widthForFont(*this, Metrics::kScrollBarThickness);
}

std::int32_t ChordRowView::preferredHeight() const
{
    return 2 * Metrics::kGutter + toolbarHeight() + Metrics::kGap + row_.preferredHeight() + scrollBarThickness();
}

void ChordRowView::paint(juce::Graphics& g)
{
    fillPanel(g, *this, getLocalBounds().toFloat());
}

void ChordRowView::lookAndFeelChanged()
{
    gridLabel_.setFont(textFont(*this));
    resized();
}

void ChordRowView::resized()
{
    viewport_.setScrollBarThickness(scrollBarThickness());
    auto area = getLocalBounds().reduced(Metrics::kGutter);
    auto toolbar = area.removeFromTop(toolbarHeight());
    grid_.setBounds(toolbar.removeFromRight(widthForFont(*this, kGridMenuWidth)));
    toolbar.removeFromRight(Metrics::kGap);
    gridLabel_.setBounds(toolbar.removeFromRight(textWidth(gridLabel_.getFont(), kGridLabel)));
    area.removeFromTop(Metrics::kGap);
    viewport_.setBounds(area);
    row_.setVisibleWidth(area.getWidth());
}

} // namespace guitarcomposer::plugin
