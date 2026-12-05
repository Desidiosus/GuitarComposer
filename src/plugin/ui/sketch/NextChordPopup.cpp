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
constexpr auto kNoScaleText = "No scale yet. Pick one in the Scales panel to get ideas.";
constexpr std::int32_t kPoolWidth = 160;
constexpr std::int32_t kItemGap = 12;
constexpr std::int32_t kCloseEdgeInset = 6;

} // namespace

NextChordPopup::NextChordPopup(Callbacks callbacks)
    : callbacks_(std::move(callbacks)),
      close_("Close ideas", iconPath(BinaryData::close_svg, BinaryData::close_svgSize), kIconButtonStyle),
      cards_(callbacks_.cards, kShownIdeas)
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

    addAndMakeVisible(cards_);
    // Focus stays with the chord row so its keys keep working.
    leaveFocusAlone(*this);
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
    repaint();
}

std::int32_t NextChordPopup::preferredHeight() const
{
    return widthForFont(*this, Metrics::kNextChordIdeasHeight);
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
    const auto gap = widthForFont(*this, kItemGap);
    const auto controlHeight = widthForFont(*this, Metrics::kControlHeight);
    auto row = getLocalBounds().withTrimmedLeft(Metrics::kGutter).withTrimmedRight(kCloseEdgeInset);
    close_.setBounds(row.removeFromRight(controlHeight).withSizeKeepingCentre(controlHeight, controlHeight));
    row.removeFromRight(gap);
    const auto poolWidth = widthForFont(*this, kPoolWidth);
    pool_.setBounds(row.removeFromLeft(poolWidth).withSizeKeepingCentre(poolWidth, controlHeight));
    row.removeFromLeft(gap);
    cards_.setBounds(row.withSizeKeepingCentre(row.getWidth(), widthForFont(*this, Metrics::kScaleChipHeight)));
}

void NextChordPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    juce::Path body;
    body.addRoundedRectangle(getLocalBounds().toFloat().reduced(Metrics::kOutlineWidth / 2), Metrics::kCornerRadius);
    paintPopupBody(g, palette, body);

    if (model_.chips.empty())
    {
        g.setColour(palette.parchment);
        g.setFont(textFont(*this));
        g.drawText(emptyText(), cards_.getBounds(), juce::Justification::centredLeft, true);
    }
}

} // namespace guitarcomposer::plugin
