// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ScaleBar.h"

#include "plugin/chords/ChipRowLayout.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kScaleLabel = "Scale";
constexpr auto kPickedLabel = "Current scale";
constexpr auto kDetectedLabel = "Detected scale";
constexpr auto kNoScaleText = "No scale yet. Add a chord or pick one in the Scales panel.";
constexpr auto kDetectedHint = "Worked out from the chords.";
constexpr auto kPickedHint = "The scale the song uses.";
constexpr auto kNoScaleHint = "Add a chord to work out the scale, or pick one in the Scales panel.";
constexpr auto kNameHint = "Click to find this scale in the list.";
constexpr auto kPlayHint = "Play the scale's chords.";
constexpr auto kStopHint = "Stop the scale's chords.";
constexpr auto kChordTypeHint = "Click to pick a chord type.";
constexpr auto kPreviousTypeHint = "Show the previous chord type.";
constexpr auto kNextTypeHint = "Show the next chord type.";

constexpr std::int32_t kItemGap = 10;
constexpr std::int32_t kPlayGap = 4;
// Extra height above and below the scale name, so its hover underline fits below the letters
constexpr std::int32_t kNameUnderlineSpace = 2;

juce::String chordTypeText(const ScaleChordType chordType)
{
    return textOf(chordTypeName(chordType));
}

juce::String noChipsText(const ScaleChordType chordType)
{
    return "This scale has no " + chordTypeText(chordType) + ".";
}

const char* labelTextOf(const ScaleBar::Model& model)
{
    return model.scaleName && model.detected ? kDetectedLabel : kPickedLabel;
}

const char* hintTextOf(const ScaleBar::Model& model)
{
    if (!model.scaleName)
    {
        return kNoScaleHint;
    }
    return model.detected ? kDetectedHint : kPickedHint;
}

std::int32_t menuIdOf(const ScaleChordType chordType)
{
    return static_cast<std::int32_t>(chordType) + 1;
}

ScaleChordType chordTypeOfMenuId(const std::int32_t id)
{
    return static_cast<ScaleChordType>(id - 1);
}

} // namespace

ScaleBar::ScaleBar(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), name_([this] { return nameLook(); }, [this] { clickName(); }),
      play_("Play", playIcon(), kLargeIconSmallButtonStyle), cards_(callbacks_.cards, kScaleBarChipColumns),
      chordType_("chord type",
                 {.onStep = [this](const std::int32_t step) { stepChordType(step); },
                  .onTextClick = [this] { showChordTypeMenu(); }},
                 {.text = {.label = kScaleLabel, .text = kChordTypeHint},
                  .previous = {.label = kScaleLabel, .text = kPreviousTypeHint},
                  .next = {.label = kScaleLabel, .text = kNextTypeHint}})
{
    play_.onClick = [this] { togglePlayback(); };
    showPlayButton();
    // Focus stays with the chord row, so its keys act on the selected chord.
    disableClickFocus(play_);
    disableClickFocus(chordType_);
    addChildComponent(chordType_);
    addChildComponent(play_);
    addAndMakeVisible(cards_);
    addAndMakeVisible(name_);
    updateHint();
}

void ScaleBar::setModel(Model model)
{
    if (model == model_)
    {
        return;
    }
    model_ = std::move(model);
    updateHint();
    cards_.setChips(model_.chips);
    resized();
    repaint();
    chordType_.setText(chordTypeText(model_.chordType));
}

std::int32_t ScaleBar::preferredHeight() const
{
    return scaledToFont(*this, Metrics::kScaleChipHeight) + scaledToFont(*this, Metrics::kGap);
}

void ScaleBar::updateHint()
{
    setHint(*this, {.label = labelTextOf(model_), .text = hintTextOf(model_)});
    setHint(name_, {.label = labelTextOf(model_), .text = kNameHint});
}

juce::String ScaleBar::nameText() const
{
    return textOf(model_.scaleName.value_or(""));
}

LinkLook ScaleBar::nameLook() const
{
    const auto& palette = paletteOf(*this);
    return {.font = boldFont(*this),
            .text = nameText(),
            .colour = palette.text,
            .justification = juce::Justification::centredLeft};
}

void ScaleBar::showChordTypeMenu()
{
    auto menu = themedMenu(*this);
    for (const auto group : kChordTypeGroups)
    {
        menu.addSectionHeader(textOf(groupName(group)));
        for (const auto chordType : kScaleChordTypes)
        {
            if (groupOf(chordType) == group)
            {
                menu.addItem(menuIdOf(chordType), chordTypeText(chordType), true, chordType == model_.chordType);
            }
        }
    }
    menu.showMenuAsync(dropdownListOptions(chordType_, menuIdOf(model_.chordType)),
                       [safe = SafePointer(this)](const std::int32_t chosen)
                       {
                           if (safe != nullptr && chosen != 0)
                           {
                               safe->chooseChordType(chordTypeOfMenuId(chosen));
                           }
                       });
}

void ScaleBar::togglePlayback() const
{
    if (playing_)
    {
        if (callbacks_.onStop)
        {
            callbacks_.onStop();
        }
        return;
    }
    if (callbacks_.onPlay)
    {
        callbacks_.onPlay(model_.chips);
    }
}

void ScaleBar::clickName() const
{
    if (callbacks_.onNameClick)
    {
        callbacks_.onNameClick();
    }
}

void ScaleBar::chooseChordType(const ScaleChordType chordType) const
{
    if (callbacks_.onChordTypeChange)
    {
        callbacks_.onChordTypeChange(chordType);
    }
}

void ScaleBar::stepChordType(const std::int32_t step) const
{
    chooseChordType(steppedChordType(model_.chordType, step));
}

juce::Rectangle<std::int32_t> ScaleBar::contentArea() const
{
    return getLocalBounds().reduced(Metrics::kGutter, 0);
}

juce::Rectangle<std::int32_t> ScaleBar::playButtonArea() const
{
    return contentArea().withWidth(scaledToFont(*this, Metrics::kSmallButtonSize));
}

juce::Rectangle<std::int32_t> ScaleBar::nameColumn() const
{
    return contentArea()
        .withLeft(playButtonArea().getRight() + scaledToFont(*this, kPlayGap))
        .withWidth(scaledToFont(*this, Metrics::kScaleNameWidth));
}

void ScaleBar::setPlaying(const bool playing)
{
    if (std::exchange(playing_, playing) != playing)
    {
        showPlayButton();
    }
}

void ScaleBar::showPlayButton()
{
    setPlayOrStop(play_, playing_);
    setHint(play_, {.label = kScaleLabel, .text = playing_ ? kStopHint : kPlayHint});
}

ScaleBar::TextAreas ScaleBar::textAreas() const
{
    const auto labelHeight = scaledToFont(*this, Metrics::kScaleLabelLineHeight);
    const auto gap = scaledToFont(*this, Metrics::kScaleLabelGap);
    const auto nameHeight = scaledToFont(*this, Metrics::kScaleNameLineHeight);
    const auto column = nameColumn();
    auto lines = column.withSizeKeepingCentre(column.getWidth(), labelHeight + gap + nameHeight);
    return {.label = lines.removeFromTop(labelHeight).toFloat(), .name = lines.withTrimmedTop(gap).toFloat()};
}

void ScaleBar::resized()
{
    const auto nameArea = textAreas().name;
    const auto name = nameLook();
    name_.setBounds(nameArea.withWidth(fittedTextWidth(name.font, name.text, nameArea))
                        .expanded(0.0f, scaledLength(*this, kNameUnderlineSpace))
                        .getSmallestIntegerContainer());
    // The chord type field stays visible without chips, so the user can choose another type.
    const bool hasScale = model_.scaleName.has_value();
    chordType_.setVisible(hasScale);
    name_.setVisible(hasScale);
    play_.setVisible(hasScale && !model_.chips.empty());
    const auto buttonSize = scaledToFont(*this, Metrics::kSmallButtonSize);
    play_.setBounds(playButtonArea().withSizeKeepingCentre(buttonSize, buttonSize));
    if (!hasScale)
    {
        cards_.setBounds({});
        return;
    }

    const auto gap = scaledToFont(*this, kItemGap);
    auto area = contentArea().withLeft(nameColumn().getRight() + gap);

    const auto fieldWidth = scaledToFont(*this, Metrics::kChordTypeFieldWidth);
    chordType_.setBounds(area.removeFromRight(fieldWidth)
                             .withSizeKeepingCentre(fieldWidth, scaledToFont(*this, Metrics::kControlHeight)));
    area.removeFromRight(gap);

    cards_.setBounds(area.withSizeKeepingCentre(area.getWidth(), scaledToFont(*this, Metrics::kScaleChipHeight)));
}

void ScaleBar::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintRaisedSurface(g, palette, getLocalBounds().toFloat());

    const auto areas = textAreas();
    g.setFont(smallFont(*this));
    g.setColour(palette.secondaryText);
    g.drawText(labelTextOf(model_), areas.label, juce::Justification::centredLeft, false);

    g.setFont(textFont(*this));
    if (!model_.scaleName)
    {
        const auto noScaleArea = areas.name.withRight(static_cast<float>(contentArea().getRight()));
        g.drawText(kNoScaleText, noScaleArea, juce::Justification::centredLeft, true);
    }
    else if (model_.chips.empty() && !cards_.getBounds().isEmpty())
    {
        g.drawText(noChipsText(model_.chordType), cards_.getBounds().toFloat(), juce::Justification::centredLeft, true);
    }
}

} // namespace guitarcomposer::plugin
