// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/NextChordPopup.h"

#include "BinaryData.h"
#include "plugin/Utf8Text.h"
#include "plugin/sketch/Suggestions.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kNoSeedText = "Select a chord to see what could come next.";
constexpr auto kNoScaleText = "No scale yet. Pick one in the Scales tab to get ideas.";
constexpr std::int32_t kSideInset = 20;
constexpr std::int32_t kCloseInset = 8;
constexpr std::int32_t kCardWidth = 132;
constexpr std::int32_t kTitleGap = 12;

} // namespace

NextChordPopup::NextChordPopup(Callbacks callbacks)
    : callbacks_(std::move(callbacks)),
      close_("Close ideas", iconPath(BinaryData::close_svg, BinaryData::close_svgSize), kBarButtonStyle),
      cards_(callbacks_.cards), shadower_(popupShadow())
{
    setHint(*this, {.label = kNextChordIdeasLabel, .text = "Chords that could come after the selected one."});

    pool_.onChange = [this](const theory::SuggestionPool pool)
    {
        if (callbacks_.poolChosen)
        {
            callbacks_.poolChosen(pool);
        }
    };
    setHint(pool_, {.label = kNextChordIdeasLabel,
                    .text = "Suggest chords from the scale only, or also a few borrowed from outside it."});
    addAndMakeVisible(pool_);

    close_.onClick = [this]
    {
        if (callbacks_.closed)
        {
            callbacks_.closed();
        }
    };
    setHint(close_, {.label = kNextChordIdeasLabel, .text = "Close the ideas."});
    addAndMakeVisible(close_);

    viewport_.setViewedComponent(&cards_, false);
    addChildComponent(viewport_);
    // Focus stays with the chord row so its keys keep working.
    leaveFocusAlone(*this);
    shadower_.setOwner(this);
}

void NextChordPopup::setModel(Model model)
{
    if (model == model_)
    {
        return;
    }
    model_ = std::move(model);
    pool_.setValue(model_.pool);
    cards_.setChips(model_.chips);
    viewport_.setViewPosition(0, 0);
    viewport_.setVisible(!model_.chips.empty());
    resized();
    repaint();
}

std::int32_t NextChordPopup::cardsWidth(const std::size_t count) const
{
    return cards_.widthFor(count, widthForFont(*this, kCardWidth));
}

juce::Point<std::int32_t> NextChordPopup::preferredSize() const
{
    const auto width = 2 * widthForFont(*this, kSideInset) + cardsWidth(kShownIdeas);
    const auto height = 2 * widthForFont(*this, kCloseInset) + widthForFont(*this, Metrics::kControlHeight) +
                        widthForFont(*this, Metrics::kGutter) + widthForFont(*this, Metrics::kTwoLineControlHeight) +
                        widthForFont(*this, Metrics::kScrollBarThickness);
    return {width, height};
}

juce::String NextChordPopup::emptyText() const
{
    if (!model_.seedName)
    {
        return kNoSeedText;
    }
    if (!model_.hasScale)
    {
        return kNoScaleText;
    }
    return "Nothing to suggest after " + textOf(*model_.seedName) + ".";
}

void NextChordPopup::resized()
{
    const auto closeInset = widthForFont(*this, kCloseInset);
    const auto sideInset = widthForFont(*this, kSideInset);
    auto header = getLocalBounds().reduced(closeInset).removeFromTop(widthForFont(*this, Metrics::kControlHeight));
    const auto buttonSize = header.getHeight();
    close_.setBounds(header.removeFromRight(buttonSize));
    header.setLeft(sideInset);
    titleArea_ = header.removeFromLeft(textWidth(textFont(*this).boldened(), kNextChordIdeasLabel));
    header.removeFromLeft(widthForFont(*this, kTitleGap));
    pool_.setBounds(header.removeFromLeft(pool_.preferredSize().x));

    const auto cardHeight = widthForFont(*this, Metrics::kTwoLineControlHeight);
    const auto barThickness = widthForFont(*this, Metrics::kScrollBarThickness);
    cardRow_ = juce::Rectangle<std::int32_t>(sideInset, header.getBottom() + widthForFont(*this, Metrics::kGutter),
                                             getWidth() - 2 * sideInset, cardHeight);
    viewport_.setScrollBarThickness(barThickness);
    viewport_.setBounds(cardRow_.withHeight(cardHeight + barThickness));
    cards_.setSize(cardsWidth(model_.chips.size()), cardHeight);
}

void NextChordPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    juce::Path body;
    body.addRoundedRectangle(getLocalBounds().toFloat().reduced(Metrics::kPopupOutlineWidth / 2),
                             Metrics::kCornerRadius);
    paintPopupBody(g, palette, body);

    g.setColour(palette.text);
    g.setFont(textFont(*this).boldened());
    g.drawText(kNextChordIdeasLabel, titleArea_, juce::Justification::centredLeft, false);
    if (model_.chips.empty())
    {
        g.setColour(palette.dimText);
        g.setFont(textFont(*this));
        g.drawText(emptyText(), cardRow_, juce::Justification::centredLeft, true);
    }
}

} // namespace guitarcomposer::plugin
