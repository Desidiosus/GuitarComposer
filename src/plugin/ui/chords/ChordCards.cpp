// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordCards.h"

#include "plugin/Utf8Text.h"
#include "plugin/chords/ChipRowLayout.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordColours.h"
#include "plugin/ui/chords/ChordDrag.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kNoShapeHint = "has no shape on this tuning.";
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

juce::ScaledImage chipDragImage(const juce::Component& component, const std::span<const ChipFace> faces,
                                const juce::Rectangle<std::int32_t> chipArea, const std::int32_t gap)
{
    const auto scale = juce::Component::getApproximateScaleFactorForComponent(&component);
    const auto count = static_cast<std::int32_t>(faces.size());
    const auto width = count * chipArea.getWidth() + (count - 1) * gap + 2 * kDragImageMargin;
    const auto height = chipArea.getHeight() + 2 * kDragImageMargin;
    juce::Image image(juce::Image::ARGB, juce::roundToInt(static_cast<float>(width) * scale),
                      juce::roundToInt(static_cast<float>(height) * scale), true);
    juce::Graphics g(image);
    g.addTransform(
        juce::AffineTransform::translation(static_cast<float>(kDragImageMargin), static_cast<float>(kDragImageMargin))
            .scaled(scale));
    auto area = chipArea;
    for (const auto& face : faces)
    {
        fillDragBorder(g, paletteOf(component), area.toFloat(), Metrics::kControlRadius, Metrics::kDragBorderWidth);
        paintChordChip(g, component, area, face, false);
        area.translate(chipArea.getWidth() + gap, 0);
    }
    return {image, scale};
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
        setHint(*this, {.label = name_, .text = hasShape() ? cards_.options_.hint : kNoShapeHint});
        shapeNumeral();
        if (isMouseOver() && !isCurrentlyBlockedByAnotherModalComponent())
        {
            reportHoveredChord();
        }
    }

    void lookAndFeelChanged() override { shapeNumeral(); }

    // The font size comes from the look-and-feel, which a card only has once it is in the window.
    void parentHierarchyChanged() override { shapeNumeral(); }

    void paint(juce::Graphics& g) override
    {
        if (hasShape())
        {
            paintChordChip(g, *this, getLocalBounds(), face(), hovered_);
        }
        else
        {
            g.beginTransparencyLayer(Metrics::kDisabledAlpha);
            paintChordChip(g, *this, getLocalBounds(), face(), false);
            g.endTransparencyLayer();
        }
        if (cards_.marks_.ringedChip == index_)
        {
            paintSelectionRing(g, paletteOf(*this), getLocalBounds().toFloat(), Metrics::kControlRadius,
                               pixelGridOf(g, *this));
        }
    }

    void mouseEnter(const juce::MouseEvent&) override
    {
        hovered_ = true;
        reportHoveredChord();
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        hovered_ = false;
        cards_.callbacks_.onHoveredChordChange(std::nullopt);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        if (hasShape() && cards_.callbacks_.onClick)
        {
            cards_.callbacks_.onClick(chip());
        }
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (!hasShape() || !canStartChipDrag(*this, event))
        {
            return;
        }
        const std::array faces{face()};
        // Start the drag before onDragStart, which may commit typing and change the cards.
        startChipDrag(*this,
                      {{.chord = cards_.callbacks_.chordOf(chip()),
                        .text = {.label = chip().name, .numeral = chip().numeral, .fit = chip().fit}}},
                      faces, 0, getLocalBounds(), event.getMouseDownPosition());
        if (cards_.callbacks_.onDragStart)
        {
            cards_.callbacks_.onDragStart();
        }
    }

  private:
    [[nodiscard]] const ScaleChip& chip() const { return cards_.chips_[index_]; }

    [[nodiscard]] bool hasShape() const { return !std::ranges::contains(cards_.marks_.chipsWithoutShape, index_); }

    [[nodiscard]] ChipFace face() const
    {
        return {.fit = chip().fit,
                .name = name_,
                .numeral = numeral_,
                .sidePadding = cards_.options_.sidePadding,
                .topPadding = cards_.options_.topPadding};
    }

    void reportHoveredChord() const
    {
        cards_.callbacks_.onHoveredChordChange(hasShape() ? std::optional(cards_.callbacks_.chordOf(chip()))
                                                          : std::nullopt);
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
    bool hovered_ = false;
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

    auto text = area.reduced(scaledToFont(component, face.sidePadding), scaledToFont(component, face.topPadding));
    const auto nameArea = text.removeFromTop(scaledToFont(component, Metrics::kScaleChipNameHeight));
    text.removeFromTop(scaledToFont(component, Metrics::kScaleChipNumeralGap));
    const auto numeralArea = text.withHeight(scaledToFont(component, Metrics::kScaleChipNumeralHeight)).toFloat();
    g.setColour(colours.name);
    g.setFont(chipNameFont(component, face.name, nameArea.getWidth()));
    g.drawText(face.name, nameArea, juce::Justification::centredLeft, true);
    g.setColour(colours.numeral);
    face.numeral.paint(g, numeralArea, juce::Justification::centredLeft);
}

bool canStartChipDrag(juce::Component& source, const juce::MouseEvent& event)
{
    return event.getDistanceFromDragStart() >= kDragThreshold && !isDragAndDropActiveIn(source);
}

void startChipDrag(juce::Component& source, std::vector<DraggedChord> chords, const std::span<const ChipFace> faces,
                   const std::size_t grabbedChipIndex, const juce::Rectangle<std::int32_t> grabbedChipArea,
                   const juce::Point<std::int32_t> mouseDownPosition)
{
    auto* container = juce::DragAndDropContainer::findParentDragContainerFor(&source);
    if (container == nullptr)
    {
        return;
    }
    const auto gap = scaledToFont(source, Metrics::kScaleChipGap);
    const auto chipArea = grabbedChipArea.withZeroOrigin();
    const auto grabbedChipLeft = static_cast<std::int32_t>(grabbedChipIndex) * (chipArea.getWidth() + gap);
    const auto offsetInChip = mouseDownPosition - grabbedChipArea.getPosition();
    const auto offsetFromMouse = -(offsetInChip + juce::Point(grabbedChipLeft + kDragImageMargin, kDragImageMargin));
    container->startDragging(chordDragDescription(std::move(chords)), &source,
                             chipDragImage(source, faces, chipArea, gap), false, &offsetFromMouse);
    // Keeps the chord row scrolling while the pointer rests at its edge.
    source.beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
}

ChordCards::ChordCards(Callbacks callbacks, const std::size_t columns, const ChordCardsOptions options)
    : callbacks_(std::move(callbacks)), columns_(columns), options_(options)
{
    setInterceptsMouseClicks(false, true);
}

ChordCards::~ChordCards() = default;

// Spare cards are hidden and kept, since one of them may be mid-drag.
void ChordCards::setChips(std::vector<ScaleChip> chips, ChipMarks marks)
{
    if (chips == chips_ && marks == marks_)
    {
        return;
    }
    chips_ = std::move(chips);
    marks_ = std::move(marks);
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

std::size_t ChordCards::chipsPerRow() const
{
    return options_.wrapsChips ? columns_ : std::max(columns_, chips_.size());
}

std::int32_t ChordCards::preferredHeight() const
{
    const auto rows = static_cast<std::int32_t>((chips_.size() + chipsPerRow() - 1) / chipsPerRow());
    const auto gap = scaledToFont(*this, options_.gap);
    return std::max(0, rows * (scaledToFont(*this, options_.chipHeight) + gap) - gap);
}

void ChordCards::resized()
{
    const auto gap = scaledToFont(*this, options_.gap);
    const auto chipHeight = scaledToFont(*this, options_.chipHeight);
    const auto spans = layoutChipRow(chipsPerRow(), columns_, getWidth(), gap);
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        const auto [left, width] = spans[index % chipsPerRow()];
        const auto row = static_cast<std::int32_t>(index / chipsPerRow());
        cards_[index]->setBounds(left, row * (chipHeight + gap), width, chipHeight);
    }
}

} // namespace guitarcomposer::plugin
