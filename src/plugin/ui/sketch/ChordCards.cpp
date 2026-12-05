// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordCards.h"

#include "plugin/Utf8Text.h"
#include "plugin/sketch/ChipRowLayout.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/NumeralPaint.h"
#include "plugin/ui/sketch/ChordColours.h"

#include <cstddef>
#include <cstdint>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kCardHint = "Click to play. Drag onto the chords to add it.";
constexpr std::int32_t kDragThreshold = 4;
constexpr auto kLiftedChipMargin = static_cast<std::int32_t>(Metrics::kLiftedEdgeWidth);

void paintChipFill(juce::Graphics& g, const ChordColours& colours, const juce::Rectangle<float> area,
                   const bool isMouseOver)
{
    g.setColour(isMouseOver ? colours.hoverFill : colours.fill);
    g.fillRoundedRectangle(area, Metrics::kControlRadius);
    if (colours.outline)
    {
        g.setColour(*colours.outline);
        strokeInside(g, area, Metrics::kControlRadius, Metrics::kOutlineWidth);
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

    void paint(juce::Graphics& g) override { paintChip(g, isMouseOver()); }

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
            const auto offsetFromMouse =
                -(event.getMouseDownPosition() + juce::Point(kLiftedChipMargin, kLiftedChipMargin));
            // Start the drag before dragStarted, which may commit typing and change the cards.
            container->startDragging(kScaleChipDragDescription, this, liftedImage(), false, &offsetFromMouse);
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

    void paintChip(juce::Graphics& g, const bool hovered) const
    {
        const auto colours = chordColours(paletteOf(*this), chip().fit);
        paintChipFill(g, colours, getLocalBounds().toFloat(), hovered);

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

    [[nodiscard]] juce::ScaledImage liftedImage() const
    {
        const auto scale = static_cast<float>(getApproximateScaleFactorForComponent(this));
        const auto area = getLocalBounds().expanded(kLiftedChipMargin);
        juce::Image image(juce::Image::ARGB, juce::roundToInt(static_cast<float>(area.getWidth()) * scale),
                          juce::roundToInt(static_cast<float>(area.getHeight()) * scale), true);
        juce::Graphics g(image);
        g.addTransform(juce::AffineTransform::translation(static_cast<float>(kLiftedChipMargin),
                                                          static_cast<float>(kLiftedChipMargin))
                           .scaled(scale));
        fillLiftedEdge(g, paletteOf(*this), getLocalBounds().toFloat(), Metrics::kControlRadius,
                       Metrics::kLiftedEdgeWidth);
        paintChip(g, false);
        return {image, scale};
    }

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
