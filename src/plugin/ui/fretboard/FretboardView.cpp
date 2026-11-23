// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/FretboardView.h"

#include "plugin/Utf8Text.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kTuningMenuWidth = 190;
constexpr std::int32_t kCapoMenuWidth = 100;

juce::String tuningName(const guitar::Tuning& tuning)
{
    return tuning.id == guitar::kCustomTuningId ? juce::String("Custom") : textOf(tuning.name);
}

} // namespace

FretboardView::FretboardView(const guitar::TuningCatalogue& tunings, Callbacks callbacks)
{
    fillTunings(tunings);
    setHint(tuning_, {.label = "Tuning", .text = "Changes the guitar's tuning for this project."});
    setHint(capo_, {.label = "Capo", .text = "Sets the capo fret for this project."});
    tuning_.onChoose = std::move(callbacks.tuningChosen);
    capo_.onChoose = std::move(callbacks.capoChosen);
    board_.onClick = std::move(callbacks.noteClicked);
    board_.onEdit = std::move(callbacks.noteEdited);

    viewport_.setViewedComponent(&board_, false);
    viewport_.setScrollBarsShown(false, true);
    addAndMakeVisible(tuning_);
    addAndMakeVisible(capo_);
    addAndMakeVisible(viewport_);
}

void FretboardView::fillTunings(const guitar::TuningCatalogue& tunings)
{
    std::vector<ValueMenu<guitar::Tuning>::Entry> entries;
    std::optional<guitar::TuningCategory> category;
    for (const auto& tuning : tunings.supportedTunings())
    {
        juce::String heading;
        if (tuning.category != category)
        {
            category = tuning.category;
            heading = juce::String(std::string(guitar::categoryName(tuning.category)));
        }
        entries.push_back({.value = tuning, .label = tuningName(tuning), .heading = heading});
    }
    tuning_.setItems(std::move(entries));
}

void FretboardView::showTuning(const guitar::Tuning& tuning)
{
    if (!tuning_.setValue(tuning))
    {
        tuning_.setText(tuningName(tuning), juce::dontSendNotification);
    }
}

void FretboardView::setModel(const FretboardModel& model)
{
    showTuning(model.tuning);
    capo_.show(model.neck.capo, model.highestCapo);
    const bool flipped = model.neck.leftHanded != leftHanded_;
    const auto distance = flipped ? 0 : scrolledFromNut();
    leftHanded_ = model.neck.leftHanded;
    board_.setModel(model);
    scrollFromNut(distance);
}

void FretboardView::scrollToShow(const guitar::Shape& shape)
{
    const auto area = board_.shapeArea(shape);
    if (!area)
    {
        return;
    }
    const auto left =
        scrolledToShow(static_cast<float>(viewport_.getViewPositionX()), static_cast<float>(viewport_.getViewWidth()),
                       *area, leftHanded_ ? KeptEdge::Right : KeptEdge::Left);
    viewport_.setViewPosition(juce::roundToInt(left), 0);
}

std::int32_t FretboardView::headerHeight() const
{
    return widthForFont(*this, Metrics::kControlHeight);
}

std::int32_t FretboardView::scrollBarThickness() const
{
    return widthForFont(*this, Metrics::kScrollBarThickness);
}

std::int32_t FretboardView::preferredHeight() const
{
    return 2 * Metrics::kGutter + headerHeight() + Metrics::kGap + board_.preferredHeight() + scrollBarThickness();
}

void FretboardView::paint(juce::Graphics& g)
{
    fillPanel(g, *this, getLocalBounds().toFloat());
}

void FretboardView::lookAndFeelChanged()
{
    resized();
}

void FretboardView::resized()
{
    viewport_.setScrollBarThickness(scrollBarThickness());
    auto area = getLocalBounds().reduced(Metrics::kGutter);
    auto header = area.removeFromTop(headerHeight());
    capo_.setBounds(header.removeFromRight(widthForFont(*this, kCapoMenuWidth)));
    header.removeFromRight(Metrics::kGap);
    tuning_.setBounds(header.removeFromRight(widthForFont(*this, kTuningMenuWidth)));
    area.removeFromTop(Metrics::kGap);
    viewport_.setBounds(area);
    board_.setAvailableWidth(area.getWidth());
    if (area.getWidth() != viewWidth_)
    {
        viewWidth_ = area.getWidth();
        scrollFromNut(0);
    }
}

std::int32_t FretboardView::scrolledFromNut() const
{
    const auto x = viewport_.getViewPositionX();
    return leftHanded_ ? std::max(0, board_.getWidth() - viewport_.getViewWidth() - x) : x;
}

void FretboardView::scrollFromNut(const std::int32_t distance)
{
    viewport_.setViewPosition(leftHanded_ ? board_.getWidth() - viewport_.getViewWidth() - distance : distance, 0);
}

} // namespace guitarcomposer::plugin
