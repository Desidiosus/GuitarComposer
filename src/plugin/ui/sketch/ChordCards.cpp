// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordCards.h"

#include "plugin/Utf8Text.h"
#include "plugin/sketch/ChipRowLayout.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/NumeralPaint.h"
#include "plugin/ui/sketch/ChordColours.h"

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kCardHint = "Click to play. Drag onto the chords to add it.";
constexpr std::int32_t kDragThreshold = 4;

void paintChipFill(juce::Graphics& g, const ChordColours& colours, const juce::Rectangle<float> area,
                   const bool isMouseOver)
{
    g.setColour(isMouseOver ? colours.hoverFill : colours.fill);
    g.fillRoundedRectangle(area, Metrics::kControlRadius);
    if (colours.outline)
    {
        g.setColour(*colours.outline);
        g.drawRoundedRectangle(area.reduced(Metrics::kOutlineWidth / 2),
                               Metrics::kControlRadius - Metrics::kOutlineWidth / 2, Metrics::kOutlineWidth);
    }
}

} // namespace

class ChordCards::Card final : public Component
{
  public:
    Card(ChordCards& cards, const std::size_t index) : cards_(cards), index_(index)
    {
        setRepaintsOnMouseActivity(true);
        setMouseClickGrabsKeyboardFocus(false);
    }

    void showChip()
    {
        name_ = textOf(chip().name);
        setHint(*this, {.label = name_, .text = kCardHint});
        shapeNumeral();
    }

    void lookAndFeelChanged() override { shapeNumeral(); }

    // The font size comes from the look-and-feel, which a card only has once it is in the window.
    void parentHierarchyChanged() override { shapeNumeral(); }

    void paint(juce::Graphics& g) override
    {
        const auto colours = chordColours(paletteOf(*this), chip().fit);
        paintChipFill(g, colours, getLocalBounds().toFloat(), isMouseOver());

        auto text = getLocalBounds().reduced(widthForFont(*this, Metrics::kScaleChipSidePadding),
                                             widthForFont(*this, Metrics::kScaleChipTopPadding));
        const auto nameArea = text.removeFromTop(widthForFont(*this, Metrics::kScaleChipNameHeight));
        text.removeFromTop(widthForFont(*this, Metrics::kScaleChipNumeralGap));
        const auto numeralArea = text.withHeight(widthForFont(*this, Metrics::kScaleChipNumeralHeight)).toFloat();
        g.setColour(colours.name);
        g.setFont(chordNameFont(*this));
        g.drawText(name_, nameArea, juce::Justification::centredLeft, true);
        g.setColour(colours.numeral);
        numeral_.paint(g, numeralArea, juce::Justification::centredLeft);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        if (cards_.callbacks_.clicked)
        {
            cards_.callbacks_.clicked(chip());
        }
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (event.getDistanceFromDragStart() < kDragThreshold)
        {
            return;
        }
        if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this);
            container != nullptr && !container->isDragAndDropActive())
        {
            // Start the drag before dragStarted, which may commit typing and change the cards.
            container->startDragging(kScaleChipDragDescription, this);
            if (cards_.callbacks_.dragStarted)
            {
                cards_.callbacks_.dragStarted(chip());
            }
            // Keeps the chord row scrolling while the pointer rests at its edge.
            beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
        }
    }

  private:
    [[nodiscard]] const ScaleChip& chip() const { return cards_.chips_[index_]; }

    void shapeNumeral()
    {
        if (index_ < cards_.chips_.size())
        {
            numeral_ = ShapedNumeral(chip().numeral, numeralFont(*this));
        }
        repaint();
    }

    ChordCards& cards_;
    std::size_t index_;
    juce::String name_;
    ShapedNumeral numeral_;
};

ChordCards::ChordCards(Callbacks callbacks, const std::size_t slots) : callbacks_(std::move(callbacks)), slots_(slots)
{
    setInterceptsMouseClicks(false, true);
}

ChordCards::~ChordCards() = default;

// Spare cards are hidden and kept, since one of them may be mid-drag.
void ChordCards::setChips(std::vector<ScaleChip> chips)
{
    if (chips == chips_)
    {
        return;
    }
    chips_ = std::move(chips);
    while (cards_.size() < chips_.size())
    {
        cards_.push_back(std::make_unique<Card>(*this, cards_.size()));
        addChildComponent(*cards_.back());
    }
    for (std::size_t index = 0; index < cards_.size(); ++index)
    {
        const bool shown = index < chips_.size();
        if (shown)
        {
            cards_[index]->showChip();
        }
        cards_[index]->setVisible(shown);
    }
    resized();
}

std::int32_t ChordCards::widthFor(const std::int32_t cardWidth) const
{
    const auto cards = static_cast<std::int32_t>(slots_);
    const auto gap = widthForFont(*this, Metrics::kScaleChipGap);
    return std::max(0, cards * (cardWidth + gap) - gap);
}

void ChordCards::resized()
{
    const auto area = getLocalBounds();
    const auto spans =
        layoutChipRow(chips_.size(), slots_, area.getWidth(), widthForFont(*this, Metrics::kScaleChipGap));
    for (const auto& [card, span] : std::views::zip(cards_, spans))
    {
        card->setBounds(area.withX(span.left).withWidth(span.width));
    }
}

} // namespace guitarcomposer::plugin
