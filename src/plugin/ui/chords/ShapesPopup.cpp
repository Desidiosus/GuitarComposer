// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ShapesPopup.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kCardHint = "Click to try this shape.";
constexpr auto kDoneHint = "Close the shapes. A shape you are trying stays until you press Keep or Cancel.";

} // namespace

ShapesPopup::ShapesPopup(Callbacks callbacks, const juce::String& hintLabel)
    : grid_({.onClick =
                 [this, onPick = std::move(callbacks.onPick)](const guitar::LibraryCard& card)
             {
                 const juce::ScopedValueSetter whilePicking(pickingShape_, true);
                 onPick(card.shape);
             },
             .onToggleKnown = std::move(callbacks.onToggleKnown)},
            {.label = hintLabel, .text = kCardHint}),
      done_("Done", WordButtonStyle::Raised, checkIcon())
{
    viewport_.setViewedComponent(&grid_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    done_.onClick = [this] { close(); };
    setHint(done_, {.label = hintLabel, .text = kDoneHint});
    addAndMakeVisible(done_);
    disableClickFocus(viewport_);
    disableClickFocus(done_);
}

void ShapesPopup::open(const Component& anchor)
{
    focusBeforeOpening_ = getCurrentlyFocusedComponent();
    showOverWindowOf(anchor);
    resized();
    viewport_.setViewPosition(0, 0);
    scrollToRingedCard();
}

void ShapesPopup::close()
{
    if (isVisible())
    {
        ModalPopup::close();
        restoreFocus(focusBeforeOpening_);
    }
}

void ShapesPopup::setModel(Model model)
{
    const bool ringedCardChanged = model.marks.ringedCard != grid_.marks().ringedCard;
    title_ = std::move(model.title);
    grid_.setCards(std::move(model.cards), false, model.mirrored);
    grid_.setMarks(model.marks);
    grid_.layOut(viewport_);
    repaint(headerArea());
    // Scrolling after a click would put another card under the pointer.
    if (ringedCardChanged && !pickingShape_)
    {
        scrollToRingedCard();
    }
}

juce::Rectangle<std::int32_t> ShapesPopup::dialogArea() const
{
    const auto area = getLocalBounds().toFloat() * Metrics::kShapesPopupWindowFraction;
    const auto width = std::min(juce::roundToInt(area.getWidth()), scaledToFont(*this, Metrics::kShapesPopupMaxWidth));
    return getLocalBounds().withSizeKeepingCentre(width, juce::roundToInt(area.getHeight()));
}

juce::Rectangle<std::int32_t> ShapesPopup::headerArea() const
{
    return dialogArea()
        .reduced(Metrics::kToolbarGap, 0)
        .withTrimmedTop(Metrics::kGutter)
        .withHeight(scaledToFont(*this, Metrics::kShapesPopupHeaderHeight));
}

juce::Rectangle<std::int32_t> ShapesPopup::footerArea() const
{
    const auto height = scaledToFont(*this, Metrics::kControlHeight) + 2 * Metrics::kShapesPopupFooterPadding;
    return dialogArea().removeFromBottom(height);
}

void ShapesPopup::resized()
{
    const auto footer = footerArea();
    done_.setBounds(footer.reduced(Metrics::kToolbarGap, Metrics::kShapesPopupFooterPadding)
                        .removeFromRight(done_.preferredWidth()));
    viewport_.setScrollBarThickness(scaledToFont(*this, Metrics::kScrollThumbThickness));
    viewport_.setBounds(dialogArea()
                            .withTop(headerArea().getBottom() + Metrics::kGutter)
                            .withBottom(footer.getY())
                            .withTrimmedLeft(Metrics::kToolbarGap)
                            .withTrimmedRight(Metrics::kGutter));
    grid_.layOut(viewport_);
}

void ShapesPopup::scrollToRingedCard()
{
    const auto ringedCard = grid_.marks().ringedCard;
    const auto card = ringedCard ? grid_.cardBounds(*ringedCard) : std::nullopt;
    if (!card)
    {
        return;
    }
    const auto view = viewport_.getViewArea();
    if (card->getY() < view.getY() || card->getBottom() > view.getBottom())
    {
        viewport_.setViewPosition(0, card->getY());
    }
}

void ShapesPopup::paint(juce::Graphics& g)
{
    ModalPopup::paint(g);
    const auto& palette = paletteOf(*this);
    const auto dialog = dialogArea().toFloat();
    paintPopupShadow(g, palette, dialog);
    paintPopupBox(g, palette, dialog);
    drawTitle(g, *this, title_, headerArea());
    const auto pixels = pixelGridOf(g, *this);
    const auto line = footerArea().toFloat().reduced(Metrics::kOutlineWidth, 0);
    g.setColour(palette.popupOutline);
    g.fillRect(line.withY(pixels.y(line.getY())).withHeight(pixels.size(Metrics::kOutlineWidth)));
}

} // namespace guitarcomposer::plugin
