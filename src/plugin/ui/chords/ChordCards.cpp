// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordCards.h"

#include "plugin/Utf8Text.h"
#include "plugin/chords/ChipRowLayout.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordColours.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <algorithm>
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
constexpr auto kDragImageMargin = static_cast<std::int32_t>(Metrics::kDragBorderWidth);

juce::Font chipNameFont(const juce::Component& component, const juce::String& name, const std::int32_t maxWidth)
{
    if (const auto font = chordNameFont(component); textWidth(font, name) <= maxWidth)
    {
        return font;
    }
    const auto longNameFont = scaledFont(component, Metrics::kChipLongNameFontSize, FontWeight::Bold);
    const auto width = textWidth(longNameFont, name);
    if (width <= maxWidth)
    {
        return longNameFont;
    }
    const auto fittingSize = Metrics::kChipLongNameFontSize * static_cast<float>(maxWidth) / static_cast<float>(width);
    return scaledFont(component, std::max(fittingSize, Metrics::kChipNameMinFontSize), FontWeight::Bold);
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
        if (cards_.callbacks_.onClick)
        {
            cards_.callbacks_.onClick(chip());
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
                -(event.getMouseDownPosition() + juce::Point(kDragImageMargin, kDragImageMargin));
            // Start the drag before onDragStart, which may commit typing and change the cards.
            container->startDragging(kScaleChipDragDescription, this, dragImage(), false, &offsetFromMouse);
            if (cards_.callbacks_.onDragStart)
            {
                cards_.callbacks_.onDragStart(chip());
            }
            // Keeps the chord row scrolling while the pointer rests at its edge.
            beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
        }
    }

  private:
    [[nodiscard]] const ScaleChip& chip() const { return cards_.chips_[index_]; }

    void paintChip(juce::Graphics& g, const bool hovered) const
    {
        paintChordChip(g, *this, getLocalBounds(), {.fit = chip().fit, .name = name_, .numeral = numeral_}, hovered);
    }

    [[nodiscard]] juce::ScaledImage dragImage() const
    {
        const auto scale = getApproximateScaleFactorForComponent(this);
        const auto area = getLocalBounds().expanded(kDragImageMargin);
        juce::Image image(juce::Image::ARGB, juce::roundToInt(static_cast<float>(area.getWidth()) * scale),
                          juce::roundToInt(static_cast<float>(area.getHeight()) * scale), true);
        juce::Graphics g(image);
        g.addTransform(juce::AffineTransform::translation(static_cast<float>(kDragImageMargin),
                                                          static_cast<float>(kDragImageMargin))
                           .scaled(scale));
        fillDragBorder(g, paletteOf(*this), getLocalBounds().toFloat(), Metrics::kControlRadius,
                       Metrics::kDragBorderWidth);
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

void paintChordChip(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<std::int32_t> area,
                    const ChipFace& face, const bool hovered)
{
    const auto colours = chordColours(paletteOf(component), face.fit);
    g.setColour(hovered ? colours.hoverFill : colours.fill);
    g.fillRoundedRectangle(area.toFloat(), Metrics::kControlRadius);
    if (colours.outline)
    {
        g.setColour(*colours.outline);
        strokeInside(g, area.toFloat(), Metrics::kControlRadius, Metrics::kOutlineWidth);
    }

    auto text = area.reduced(scaledToFont(component, Metrics::kScaleChipSidePadding),
                             scaledToFont(component, Metrics::kScaleChipTopPadding));
    const auto nameArea = text.removeFromTop(scaledToFont(component, Metrics::kScaleChipNameHeight));
    text.removeFromTop(scaledToFont(component, Metrics::kScaleChipNumeralGap));
    const auto numeralArea = text.withHeight(scaledToFont(component, Metrics::kScaleChipNumeralHeight)).toFloat();
    g.setColour(colours.name);
    g.setFont(chipNameFont(component, face.name, nameArea.getWidth()));
    g.drawText(face.name, nameArea, juce::Justification::centredLeft, true);
    g.setColour(colours.numeral);
    face.numeral.paint(g, numeralArea, juce::Justification::centredLeft);
}

ChordCards::ChordCards(Callbacks callbacks, const std::size_t columns)
    : callbacks_(std::move(callbacks)), columns_(columns)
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
        const bool visible = index < chips_.size();
        if (visible)
        {
            cards_[index]->showChip();
        }
        cards_[index]->setVisible(visible);
    }
    resized();
}

void ChordCards::resized()
{
    const auto area = getLocalBounds();
    const auto spans =
        layoutChipRow(chips_.size(), columns_, area.getWidth(), scaledToFont(*this, Metrics::kScaleChipGap));
    for (const auto& [card, span] : std::views::zip(cards_, spans))
    {
        card->setBounds(area.withX(span.left).withWidth(span.width));
    }
}

} // namespace guitarcomposer::plugin
