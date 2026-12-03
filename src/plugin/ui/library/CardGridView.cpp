// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/CardGridView.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ChordDiagram.h"
#include "plugin/ui/components/IconButton.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kCardInset = static_cast<std::int32_t>(Metrics::kOutlineWidth) + Metrics::kLibraryCardPadding;
constexpr float kNarrowestName = 0.8f;
constexpr IconButtonStyle kStarStyle{.buttonSize = Metrics::kSmallButtonSize};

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
    return {.minCardWidth = widthForFont(component, Metrics::kLibraryCardMinWidth),
            .cardHeight = widthForFont(component, Metrics::kLibraryCardHeight),
            .gap = Metrics::kLibraryCardGap,
            .headingHeight = widthForFont(component, Metrics::kHeadingHeight)};
}

juce::String sectionName(const guitar::CardSection section)
{
    switch (section)
    {
    case guitar::CardSection::Common:
        return "Common chords";
    case guitar::CardSection::Open:
        return "Open shapes";
    case guitar::CardSection::Movable:
        return "Movable shapes";
    case guitar::CardSection::Generated:
        break;
    }
    return "More shapes";
}

} // namespace

CardGridView::SectionRuns CardGridView::sectionRuns(const std::vector<guitar::LibraryCard>& cards, const bool bySection)
{
    if (!bySection)
    {
        return {.sizes = {cards.size()}, .headings = {}};
    }
    SectionRuns runs;
    for (std::size_t index = 0; index < cards.size(); ++index)
    {
        if (index == 0 || cards[index].section != cards[index - 1].section)
        {
            runs.sizes.push_back(0);
            runs.headings.push_back(sectionName(cards[index].section));
        }
        ++runs.sizes.back();
    }
    return runs;
}

CardGridView::CardGridView(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    setHint(*this, {});
}

void CardGridView::setCards(std::vector<guitar::LibraryCard> cards, const bool withHeadings, const bool mirrored)
{
    cards_ = std::move(cards);
    sections_ = sectionRuns(cards_, withHeadings);
    mirrored_ = mirrored;
}

void CardGridView::layOut(const std::int32_t width)
{
    grid_ = layoutCardGrid(width, sections_.sizes, !sections_.headings.empty(), gridSizesFor(*this));
    setSize(width, grid_.height);
    repaint();
    showHintFor(isMouseOver() ? targetAt(getMouseXYRelative()) : std::nullopt);
}

void CardGridView::paint(juce::Graphics& g)
{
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

void CardGridView::paintHeading(juce::Graphics& g, const GridItem& item) const
{
    g.setColour(paletteOf(*this).bone);
    g.setFont(boldFont(*this));
    g.drawText(sections_.headings[*item.heading], rectangleOf(item.bounds), juce::Justification::centredLeft);
}

void CardGridView::paintCard(juce::Graphics& g, const GridItem& item) const
{
    const auto& palette = paletteOf(*this);
    const auto& card = cards_[*item.card];
    const auto bounds = rectangleOf(item.bounds);
    const auto pixels = pixelGridOf(g, *this);
    const auto frame = onPixels(pixels, bounds.toFloat());
    g.setColour(palette.panel);
    g.fillRoundedRectangle(frame, Metrics::kCornerRadius);
    g.setColour(palette.outline);
    strokeInside(g, frame, Metrics::kCornerRadius, pixels.size(Metrics::kOutlineWidth));

    const auto star = rectangleOf(starOf(item.bounds));
    paintIconButton(g, *this, star.toFloat(), starIcon(card.known), kStarStyle, {});

    auto area = bounds.reduced(kCardInset);
    auto header = area.removeFromTop(star.getHeight()).withRight(star.getX());
    g.setColour(palette.bone);
    g.setFont(boldFont(*this));
    g.drawFittedText(card.name, header.withTrimmedLeft(Metrics::kLibraryCardNameInset),
                     juce::Justification::centredLeft, 1, kNarrowestName);

    area.removeFromTop(Metrics::kLibraryCardDiagramGap);
    const auto diagram = area.removeFromTop(widthForFont(*this, Metrics::kLibraryCardDiagramHeight));
    drawChordDiagram(g, *this, diagram.toFloat(), card.shape, card.fingering,
                     {.lines = palette.popupOutline,
                      .nut = palette.boneNut,
                      .ink = palette.parchment,
                      .root = palette.bone,
                      .background = palette.panel,
                      .mirrored = mirrored_,
                      .showPosition = !guitar::movesFreely(card),
                      .rootStrings = card.rootStrings});
}

GridRect CardGridView::starOf(const GridRect& card) const
{
    return starBounds(card, widthForFont(*this, Metrics::kSmallButtonSize), kCardInset);
}

std::optional<CardGridView::Target> CardGridView::targetAt(const juce::Point<std::int32_t> position) const
{
    const auto* item = cardItemAt(grid_, position.x, position.y);
    if (item == nullptr)
    {
        return std::nullopt;
    }
    return Target{.card = *item->card, .star = starOf(item->bounds).contains(position.x, position.y)};
}

void CardGridView::showHintFor(const std::optional<Target>& target)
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
        setHint(*this, {.label = card.name, .text = "Click to hear this shape."});
    }
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void CardGridView::mouseMove(const juce::MouseEvent& event)
{
    showHintFor(targetAt(event.getPosition()));
}

void CardGridView::mouseExit(const juce::MouseEvent&)
{
    showHintFor(std::nullopt);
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
        callbacks_.toggleKnown(cards_[target->card]);
    }
    else
    {
        callbacks_.play(cards_[target->card]);
    }
}

} // namespace guitarcomposer::plugin
