// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/NextChordPopup.h"

#include "plugin/Utf8Text.h"
#include "plugin/chords/Suggestions.h"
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
constexpr std::int32_t kScopeWidth = 160;
constexpr std::int32_t kItemGap = 12;
constexpr std::int32_t kCloseEdgeInset = 6;

} // namespace

NextChordPopup::NextChordPopup(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), close_("Close ideas", closeIcon(), kIconButtonStyle),
      cards_(callbacks_.cards, kMaxIdeas)
{
    setHint(*this, {.label = kNextChordIdeasLabel, .text = "Chords that could come after the selected one."});

    scope_.onChange = [this](const theory::SuggestionScope scope)
    {
        if (callbacks_.onScopeChange)
        {
            callbacks_.onScopeChange(scope);
        }
    };
    setHint(scope_, {.label = kNextChordIdeasLabel,
                     .text = "Suggest chords from the scale only, or also a few borrowed from outside it."});
    addAndMakeVisible(scope_);

    close_.onClick = [this]
    {
        if (callbacks_.onClose)
        {
            callbacks_.onClose();
        }
    };
    setHint(close_, {.label = kNextChordIdeasLabel, .text = "Close the ideas."});
    addAndMakeVisible(close_);

    addAndMakeVisible(cards_);
    // Focus stays with the chord row so its keys keep working.
    disableClickFocus(*this);
}

void NextChordPopup::setModel(Model model)
{
    if (model == model_)
    {
        return;
    }
    model_ = std::move(model);
    scope_.setValue(model_.scope);
    cards_.setChips(model_.chips);
    repaint();
}

std::int32_t NextChordPopup::preferredHeight() const
{
    return scaledToFont(*this, Metrics::kNextChordIdeasHeight);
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
    const auto gap = scaledToFont(*this, kItemGap);
    const auto controlHeight = scaledToFont(*this, Metrics::kControlHeight);
    auto row = getLocalBounds().withTrimmedLeft(Metrics::kGutter).withTrimmedRight(kCloseEdgeInset);
    close_.setBounds(row.removeFromRight(controlHeight).withSizeKeepingCentre(controlHeight, controlHeight));
    row.removeFromRight(gap);
    const auto scopeWidth = scaledToFont(*this, kScopeWidth);
    scope_.setBounds(row.removeFromLeft(scopeWidth).withSizeKeepingCentre(scopeWidth, controlHeight));
    row.removeFromLeft(gap);
    cards_.setBounds(row.withSizeKeepingCentre(row.getWidth(), scaledToFont(*this, Metrics::kScaleChipHeight)));
}

void NextChordPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintPopupBox(g, palette, getLocalBounds().toFloat());

    if (model_.chips.empty())
    {
        g.setColour(palette.secondaryText);
        g.setFont(textFont(*this));
        g.drawText(emptyText(), cards_.getBounds(), juce::Justification::centredLeft, true);
    }
}

} // namespace guitarcomposer::plugin
