// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ScaleBar.h"

#include "BinaryData.h"
#include "plugin/chords/ChipRowLayout.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <functional>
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
constexpr float kUnderlineGap = 1.0f;
constexpr float kUnderlineThickness = 1.0f;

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

float fittedTextWidth(const juce::Font& font, const juce::String& text, const juce::Rectangle<float> area)
{
    return std::min(static_cast<float>(textWidth(font, text)), area.getWidth());
}

void drawUnderline(const juce::Graphics& g, const juce::Font& font, const juce::Rectangle<float> textArea)
{
    g.fillRect(textArea.getX(), textArea.getCentreY() + font.getDescent() + kUnderlineGap, textArea.getWidth(),
               kUnderlineThickness);
}

juce::Rectangle<std::int32_t> squareAt(const juce::Rectangle<std::int32_t> column, const std::int32_t size)
{
    return column.withSizeKeepingCentre(size, size);
}

} // namespace

class ScaleBar::TextLink final : public Component
{
  public:
    TextLink(std::function<LinkLook()> look, std::function<void()> onClick)
        : look_(std::move(look)), onClick_(std::move(onClick))
    {
        setRepaintsOnMouseActivity(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const auto [font, text, colour, justification] = look_();
        const auto area = getLocalBounds().toFloat();
        g.setFont(font);
        g.setColour(colour);
        g.drawText(text, area, justification, true);
        if (isMouseOver())
        {
            const juce::Rectangle textArea{fittedTextWidth(font, text, area), area.getHeight()};
            drawUnderline(g, font, justification.appliedToRectangle(textArea, area));
        }
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (!event.source.hasMovedSignificantlySincePressed())
        {
            onClick_();
        }
    }

  private:
    std::function<LinkLook()> look_;
    std::function<void()> onClick_;
};

class ScaleBar::ChordTypeField final : public Component
{
  public:
    explicit ChordTypeField(ScaleBar& bar)
        : name_([&bar] { return bar.chordTypeLook(); }, [&bar] { bar.showChordTypeMenu(); }),
          previous_("Previous chord type", iconPath(BinaryData::chevron_left_svg, BinaryData::chevron_left_svgSize),
                    kScaleBarButtonStyle),
          next_("Next chord type", iconPath(BinaryData::chevron_right_svg, BinaryData::chevron_right_svgSize),
                kScaleBarButtonStyle)
    {
        previous_.onClick = [&bar] { bar.stepChordType(-1); };
        next_.onClick = [&bar] { bar.stepChordType(1); };
        setHint(name_, {.label = kScaleLabel, .text = kChordTypeHint});
        setHint(previous_, {.label = kScaleLabel, .text = kPreviousTypeHint});
        setHint(next_, {.label = kScaleLabel, .text = kNextTypeHint});
        addAndMakeVisible(previous_);
        addAndMakeVisible(name_);
        addAndMakeVisible(next_);
    }

    void paint(juce::Graphics& g) override { fieldLookOf(*this).paintSunkenArea(g, getLocalBounds().toFloat()); }

    void resized() override
    {
        auto area = getLocalBounds();
        const auto buttonSize = scaledToFont(*this, Metrics::kSmallButtonSize);
        previous_.setBounds(squareAt(area.removeFromLeft(buttonSize), buttonSize));
        next_.setBounds(squareAt(area.removeFromRight(buttonSize), buttonSize));
        name_.setBounds(FieldLook::sunkenArea(area.toFloat()).toNearestInt());
    }

  private:
    TextLink name_;
    IconButton previous_;
    IconButton next_;
};

ScaleBar::ScaleBar(Callbacks callbacks)
    : callbacks_(std::move(callbacks)),
      name_(std::make_unique<TextLink>([this] { return nameLook(); }, [this] { clickName(); })),
      play_("Play", playIcon(), kScaleBarButtonStyle), cards_(callbacks_.cards, kScaleBarChipColumns),
      chordType_(std::make_unique<ChordTypeField>(*this))
{
    play_.onClick = [this] { togglePlayback(); };
    showPlayButton();
    // Focus stays with the chord row, so typing commits when a chip lands and the keys act on the picked chord.
    disableClickFocus(play_);
    disableClickFocus(*chordType_);
    addChildComponent(*chordType_);
    addChildComponent(play_);
    addAndMakeVisible(cards_);
    addAndMakeVisible(*name_);
    updateHint();
}

ScaleBar::~ScaleBar() = default;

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
    name_->repaint();
    chordType_->repaint();
}

std::int32_t ScaleBar::preferredHeight() const
{
    return scaledToFont(*this, Metrics::kScaleChipHeight) + scaledToFont(*this, Metrics::kGap);
}

void ScaleBar::updateHint()
{
    setHint(*this, {.label = labelTextOf(model_), .text = hintTextOf(model_)});
    setHint(*name_, {.label = labelTextOf(model_), .text = kNameHint});
}

juce::String ScaleBar::nameText() const
{
    return textOf(model_.scaleName.value_or(""));
}

ScaleBar::LinkLook ScaleBar::nameLook() const
{
    const auto& palette = paletteOf(*this);
    return {.font = boldFont(*this),
            .text = nameText(),
            .colour = palette.text,
            .justification = juce::Justification::centredLeft};
}

ScaleBar::LinkLook ScaleBar::chordTypeLook() const
{
    return {.font = textFont(*this),
            .text = chordTypeText(model_.chordType),
            .colour = paletteOf(*this).text,
            .justification = juce::Justification::centred};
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
    menu.showMenuAsync(dropdownListOptions(*chordType_, menuIdOf(model_.chordType)),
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
    name_->setBounds(nameArea.withWidth(fittedTextWidth(name.font, name.text, nameArea)).getSmallestIntegerContainer());
    // Some chord types give no chips for some scales, and the chord type field is then the only way back.
    const bool hasScale = model_.scaleName.has_value();
    chordType_->setVisible(hasScale);
    name_->setVisible(hasScale);
    play_.setVisible(hasScale && !model_.chips.empty());
    const auto buttonSize = scaledToFont(*this, Metrics::kSmallButtonSize);
    play_.setBounds(squareAt(playButtonArea(), buttonSize));
    if (!hasScale)
    {
        cards_.setBounds({});
        return;
    }

    const auto gap = scaledToFont(*this, kItemGap);
    auto area = contentArea().withLeft(nameColumn().getRight() + gap);

    const auto fieldWidth = scaledToFont(*this, Metrics::kChordTypeFieldWidth);
    chordType_->setBounds(area.removeFromRight(fieldWidth)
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
