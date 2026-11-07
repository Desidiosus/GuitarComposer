// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/CardGridView.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ChordDiagram.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kCardInset = kCardGap / 2;
constexpr float kFrameThickness = 1.0f;
constexpr float kNarrowestName = 0.8f;
constexpr std::int32_t kDiagramMargin = 6;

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

struct SectionRuns
{
    std::vector<std::size_t> sizes;
    std::vector<juce::String> headings;
};

SectionRuns sectionRuns(const std::vector<guitar::LibraryCard>& cards, const bool bySection)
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

} // namespace

CardGridView::CardGridView(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    setHint(*this, {});
}

void CardGridView::setCards(std::vector<guitar::LibraryCard> cards, const bool withHeadings, const bool mirrored)
{
    cards_ = std::move(cards);
    auto [sizes, headings] = sectionRuns(cards_, withHeadings);
    sectionSizes_ = std::move(sizes);
    headings_ = std::move(headings);
    withHeadings_ = withHeadings;
    mirrored_ = mirrored;
}

void CardGridView::layOut(const std::int32_t width)
{
    grid_ = layoutCardGrid(width, sectionSizes_, withHeadings_);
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
    g.setColour(paletteOf(*this).text);
    g.setFont(textFont(*this).boldened());
    g.drawText(headings_[*item.heading], rectangleOf(item.bounds), juce::Justification::centredLeft);
}

void CardGridView::paintCard(juce::Graphics& g, const GridItem& item) const
{
    const auto& palette = paletteOf(*this);
    const auto& card = cards_[*item.card];
    const auto bounds = rectangleOf(item.bounds);
    const auto frame = bounds.toFloat().reduced(kFrameThickness / 2);
    g.setColour(palette.raised);
    g.fillRoundedRectangle(frame, Metrics::kCornerRadius);
    g.setColour(palette.outline);
    g.drawRoundedRectangle(frame, Metrics::kCornerRadius, kFrameThickness);

    const auto star = rectangleOf(starBounds(item.bounds));
    const auto& icon = starIcon(card.known);
    g.setColour(card.known ? palette.known : palette.dimText);
    g.fillPath(icon, icon.getTransformToScaleToFit(star.toFloat(), true));

    auto area = bounds.reduced(kCardInset);
    auto header = area.removeFromTop(kStarSize);
    header.removeFromRight(kStarSize + kCardInset);
    g.setColour(palette.text);
    g.setFont(textFont(*this).boldened());
    g.drawFittedText(card.name, header.withTrimmedLeft(kCardInset), juce::Justification::centredLeft, 1,
                     kNarrowestName);

    area.removeFromTop(kDiagramMargin);
    area.removeFromBottom(kDiagramMargin);
    drawChordDiagram(g, area.toFloat(), card.shape, card.fingering,
                     {.ink = palette.text,
                      .background = palette.raised,
                      .mirrored = mirrored_,
                      .showPosition = !guitar::movesFreely(card),
                      .roots = {.strings = card.rootStrings, .ink = palette.scaleRoot, .text = palette.onScaleRoot}});
}

std::optional<CardGridView::Target> CardGridView::targetAt(const juce::Point<std::int32_t> position) const
{
    const auto* item = cardItemAt(grid_, position.x, position.y);
    if (item == nullptr)
    {
        return std::nullopt;
    }
    return Target{.card = *item->card, .star = starBounds(item->bounds).contains(position.x, position.y)};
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
