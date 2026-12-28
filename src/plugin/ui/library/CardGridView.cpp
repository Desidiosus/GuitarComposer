// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/CardGridView.h"

#include "BinaryData.h"
#include "plugin/Utf8Text.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ChordDiagram.h"
#include "plugin/ui/components/IconButton.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kCardInset = static_cast<std::int32_t>(Metrics::kOutlineWidth) + Metrics::kLibraryCardPadding;
constexpr float kNarrowestName = 0.8f;
constexpr auto kNoMatchText = "No shapes match. Try another search or fewer filters.";

const Hint kMarkKnownHint{.label = "Known", .text = "Mark this shape as one you can play."};
const Hint kUnmarkKnownHint{.label = "Known", .text = "Unmark this shape if you can't play it yet."};

const juce::Path& starIcon(const bool filled)
{
    static const auto kOutline = iconPath(BinaryData::star_svg, BinaryData::star_svgSize);
    static const auto kFilled = iconPath(BinaryData::star_filled_svg, BinaryData::star_filled_svgSize);
    return filled ? kFilled : kOutline;
}

juce::Rectangle<std::int32_t> rectangleOf(const GridRect& rect)
{
    return {rect.x, rect.y, rect.width, rect.height};
}

CardGridSizes gridSizesFor(const juce::Component& component)
{
    return {.minCardWidth = scaledToFont(component, Metrics::kLibraryCardMinWidth),
            .gap = Metrics::kLibraryCardGap,
            .headingHeight = scaledToFont(component, Metrics::kHeadingHeight)};
}

bool isPositionVisible(const guitar::LibraryCard& card)
{
    return !guitar::canMoveToAnyRoot(card);
}

std::int32_t diagramHeightFor(const juce::Component& component, const std::int32_t width,
                              const guitar::LibraryCard& card)
{
    const float height = chordDiagramHeight(component, static_cast<float>(width), card.shape, isPositionVisible(card));
    return static_cast<std::int32_t>(std::ceil(height));
}

std::int32_t soundingNameHeight(const juce::Component& component, const guitar::LibraryCard& card)
{
    return card.nameUnderCapo.empty() ? 0 : scaledToFont(component, Metrics::kLibraryCardSoundingNameHeight);
}

juce::String soundingNameInBrackets(const guitar::LibraryCard& card)
{
    return "(" + textOf(card.name) + ")";
}

juce::String hintNameOf(const guitar::LibraryCard& card)
{
    return card.nameUnderCapo.empty() ? textOf(card.name)
                                      : textOf(card.nameUnderCapo) + " " + soundingNameInBrackets(card);
}

GridRect starOf(const juce::Component& component, const GridRect& cardBounds)
{
    return starBounds(cardBounds, scaledToFont(component, Metrics::kSmallButtonSize), kCardInset);
}

juce::Rectangle<std::int32_t> cardDiagramArea(const juce::Component& component, const GridRect& cardBounds,
                                              const guitar::LibraryCard& card)
{
    const auto star = rectangleOf(starOf(component, cardBounds));
    const auto inside = rectangleOf(cardBounds).reduced(kCardInset, 0);
    return inside.withTop(star.getBottom() + soundingNameHeight(component, card) + Metrics::kLibraryCardDiagramGap)
        .withHeight(diagramHeightFor(component, inside.getWidth(), card));
}

std::int32_t libraryCardHeight(const juce::Component& component, const std::int32_t cardWidth,
                               const guitar::LibraryCard& card)
{
    const auto diagram = cardDiagramArea(component, GridRect{.width = cardWidth}, card);
    return diagram.getBottom() + scaledToFont(component, Metrics::kLibraryCardBottomGap) + kCardInset;
}

juce::String categoryName(const guitar::ShapeCategory category)
{
    switch (category)
    {
    case guitar::ShapeCategory::Common:
        return "Common chords";
    case guitar::ShapeCategory::Open:
        return "Open shapes";
    case guitar::ShapeCategory::Movable:
        return "Movable shapes";
    case guitar::ShapeCategory::Generated:
        break;
    }
    return "More shapes";
}

} // namespace

CardGridView::CardGroups CardGridView::cardGroups(const std::vector<guitar::LibraryCard>& cards, const bool byCategory)
{
    if (!byCategory)
    {
        return {.sizes = {cards.size()}, .headings = {}};
    }
    CardGroups groups;
    for (std::size_t index = 0; index < cards.size(); ++index)
    {
        if (index == 0 || cards[index].category != cards[index - 1].category)
        {
            groups.sizes.push_back(0);
            groups.headings.push_back(categoryName(cards[index].category));
        }
        ++groups.sizes.back();
    }
    return groups;
}

CardGridView::CardGridView(Callbacks callbacks, Hint clickHint)
    : callbacks_(std::move(callbacks)), clickHint_(std::move(clickHint))
{
    setHint(*this, {});
}

void CardGridView::setCards(std::vector<guitar::LibraryCard> cards, const bool withHeadings, const bool mirrored)
{
    cards_ = std::move(cards);
    groups_ = cardGroups(cards_, withHeadings);
    mirrored_ = mirrored;
    pressedStar_.reset();
}

void CardGridView::setMarks(const CardMarks& marks)
{
    marks_ = marks;
}

const CardMarks& CardGridView::marks() const
{
    return marks_;
}

std::optional<juce::Rectangle<std::int32_t>> CardGridView::cardBounds(const std::size_t card) const
{
    const auto found = std::ranges::find(grid_.items, std::optional(card), &GridItem::card);
    if (found == grid_.items.end())
    {
        return std::nullopt;
    }
    return rectangleOf(found->bounds);
}

void CardGridView::setWaitingForCards(const bool waiting)
{
    waitingForCards_ = waiting;
}

bool CardGridView::isNoMatchVisible() const
{
    return cards_.empty() && !waitingForCards_;
}

bool CardGridView::isStarVisible() const
{
    return static_cast<bool>(callbacks_.onToggleKnown);
}

void CardGridView::layOut(const juce::Viewport& viewport)
{
    const auto width = viewport.getWidth() - viewport.getScrollBarThickness() - Metrics::kGap;
    auto sizes = gridSizesFor(*this);
    sizes.cardHeight = tallestCardHeight(widestCardWidth(width, sizes));
    grid_ = layoutCardGrid(width, groups_.sizes, !groups_.headings.empty(), sizes);
    setSize(width, isNoMatchVisible() ? sizes.headingHeight : grid_.height);
    repaint();
    hoverUnderMouse();
}

std::int32_t CardGridView::tallestCardHeight(const std::int32_t cardWidth) const
{
    const auto heights = cards_ | std::views::transform([&](const guitar::LibraryCard& card)
                                                        { return libraryCardHeight(*this, cardWidth, card); });
    return std::ranges::fold_left(heights, 0, std::ranges::max);
}

void CardGridView::paint(juce::Graphics& g)
{
    if (isNoMatchVisible())
    {
        paintNoMatch(g);
        return;
    }
    const auto clip = g.getClipBounds();
    for (const auto& item : grid_.items)
    {
        if (!rectangleOf(item.bounds).intersects(clip))
        {
            continue;
        }
        if (item.heading)
        {
            paintHeading(g, item);
        }
        else
        {
            paintCard(g, item);
        }
    }
}

void CardGridView::paintNoMatch(juce::Graphics& g) const
{
    g.setColour(paletteOf(*this).secondaryText);
    g.setFont(textFont(*this));
    g.drawText(kNoMatchText, getLocalBounds(), juce::Justification::centredLeft);
}

void CardGridView::paintHeading(juce::Graphics& g, const GridItem& item) const
{
    g.setColour(paletteOf(*this).text);
    g.setFont(boldFont(*this));
    g.drawText(groups_.headings[*item.heading], rectangleOf(item.bounds), juce::Justification::centredLeft);
}

void CardGridView::paintCard(juce::Graphics& g, const GridItem& item) const
{
    const auto& palette = paletteOf(*this);
    const auto& card = cards_[*item.card];
    const bool hovered = hovered_ && hovered_->card == *item.card;
    const bool onStar = hovered && hovered_->star;
    const auto fill = hovered ? palette.control : palette.panel;
    const auto bounds = rectangleOf(item.bounds);
    const auto pixels = pixelGridOf(g, *this);
    const auto frame = snappedToPixels(pixels, bounds.toFloat());
    g.setColour(fill);
    g.fillRoundedRectangle(frame, Metrics::kCornerRadius);
    paintCardBorder(g, *item.card, frame, pixels);

    const auto star = rectangleOf(starOf(*this, item.bounds));
    if (isStarVisible())
    {
        paintIconButton(g, *this, star.toFloat(), starIcon(card.known), kSmallIconButtonStyle,
                        {.highlighted = onStar, .pressed = onStar && pressedStar_ == *item.card});
    }

    paintName(g, card, bounds.reduced(kCardInset).withTrimmedLeft(Metrics::kLibraryCardNameInset), star);

    auto style = diagramStyle(palette, fill);
    style.mirrored = mirrored_;
    style.positionVisible = isPositionVisible(card);
    style.rootStrings = card.rootStrings;
    drawChordDiagram(g, *this, cardDiagramArea(*this, item.bounds, card).toFloat(), card.shape, card.fingering, style);
}

void CardGridView::paintName(juce::Graphics& g, const guitar::LibraryCard& card,
                             const juce::Rectangle<std::int32_t> area, const juce::Rectangle<std::int32_t> star) const
{
    const auto& palette = paletteOf(*this);
    const auto header = area.withHeight(star.getHeight()).withRight(star.getX());
    g.setColour(palette.text);
    g.setFont(boldFont(*this));
    const bool hasNameUnderCapo = !card.nameUnderCapo.empty();
    g.drawFittedText(textOf(hasNameUnderCapo ? card.nameUnderCapo : card.name), header,
                     juce::Justification::centredLeft, 1, kNarrowestName);
    if (!hasNameUnderCapo)
    {
        return;
    }
    const auto font = smallFont(*this);
    const auto lineBottom = header.getBottom() + soundingNameHeight(*this, card);
    const auto lineHeight = juce::roundToInt(std::ceil(font.getHeight()));
    g.setColour(palette.secondaryText);
    g.setFont(font);
    g.drawFittedText(soundingNameInBrackets(card), area.withTop(lineBottom - lineHeight).withHeight(lineHeight),
                     juce::Justification::centredLeft, 1, kNarrowestName);
}

void CardGridView::paintCardBorder(juce::Graphics& g, const std::size_t card, const juce::Rectangle<float> frame,
                                   const PixelGrid& pixels) const
{
    const auto& palette = paletteOf(*this);
    if (marks_.ringedCard == card)
    {
        paintSelectionRing(g, palette, frame, Metrics::kCornerRadius, pixels);
        return;
    }
    const bool outlined = marks_.outlinedCard == card;
    g.setColour(outlined ? palette.secondaryText : palette.cardOutline);
    strokeInside(g, frame, Metrics::kCornerRadius,
                 pixels.size(outlined ? Metrics::kOutlinedCardLineWidth : Metrics::kOutlineWidth));
}

std::optional<CardGridView::Target> CardGridView::targetAt(const juce::Point<std::int32_t> position) const
{
    const auto* item = cardItemAt(grid_, position.x, position.y);
    if (item == nullptr)
    {
        return std::nullopt;
    }
    const bool onStar = isStarVisible() && starOf(*this, item->bounds).contains(position.x, position.y);
    return Target{.card = *item->card, .star = onStar};
}

void CardGridView::setHovered(const std::optional<Target>& target)
{
    if (target != hovered_)
    {
        if (hovered_)
        {
            repaintCard(hovered_->card);
        }
        if (target)
        {
            repaintCard(target->card);
        }
        hovered_ = target;
    }
    setHintFor(target);
}

void CardGridView::hoverUnderMouse()
{
    setHovered(isMouseOver() ? targetAt(getMouseXYRelative()) : std::nullopt);
}

void CardGridView::repaintCard(const std::size_t card)
{
    if (const auto bounds = cardBounds(card))
    {
        repaint(*bounds);
    }
}

void CardGridView::setHintFor(const std::optional<Target>& target)
{
    if (!target)
    {
        setHint(*this, {});
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }
    const auto& card = cards_[target->card];
    if (target->star)
    {
        setHint(*this, card.known ? kUnmarkKnownHint : kMarkKnownHint);
    }
    else
    {
        setHint(*this, {.label = card.name.empty() ? clickHint_.label : hintNameOf(card), .text = clickHint_.text});
    }
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void CardGridView::mouseMove(const juce::MouseEvent& event)
{
    setHovered(targetAt(event.getPosition()));
}

void CardGridView::mouseExit(const juce::MouseEvent&)
{
    setHovered(std::nullopt);
}

void CardGridView::moved()
{
    hoverUnderMouse();
}

void CardGridView::mouseDown(const juce::MouseEvent& event)
{
    const auto target = targetAt(event.getPosition());
    if (!target)
    {
        return;
    }
    if (target->star)
    {
        pressedStar_ = target->card;
        repaintCard(target->card);
    }
    else
    {
        callbacks_.onClick(cards_[target->card]);
    }
}

void CardGridView::mouseDrag(const juce::MouseEvent& event)
{
    setHovered(targetAt(event.getPosition()));
}

void CardGridView::mouseUp(const juce::MouseEvent& event)
{
    const auto pressed = std::exchange(pressedStar_, std::nullopt);
    if (!pressed)
    {
        return;
    }
    repaintCard(*pressed);
    if (targetAt(event.getPosition()) == Target{.card = *pressed, .star = true})
    {
        callbacks_.onToggleKnown(cards_[*pressed]);
    }
}

} // namespace guitarcomposer::plugin
