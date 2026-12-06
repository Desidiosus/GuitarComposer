// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ScaleBar.h"

#include "BinaryData.h"
#include "plugin/sketch/ChipRowLayout.h"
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

juce::String colourText(const ScaleColour colour)
{
    return textOf(colourName(colour));
}

juce::String noChipsText(const ScaleColour colour)
{
    return "This scale has no " + colourText(colour) + ".";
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

std::int32_t menuIdOf(const ScaleColour colour)
{
    return static_cast<std::int32_t>(colour) + 1;
}

ScaleColour colourOfMenuId(const std::int32_t id)
{
    return static_cast<ScaleColour>(id - 1);
}

float shownTextWidth(const juce::Font& font, const juce::String& text, const juce::Rectangle<float> area)
{
    return std::min(static_cast<float>(textWidth(font, text)), area.getWidth());
}

void fillUnderline(const juce::Graphics& g, const juce::Font& font, const juce::Rectangle<float> textArea)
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
    TextLink(std::function<LinkLook()> look, std::function<void()> clicked)
        : look_(std::move(look)), clicked_(std::move(clicked))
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
            const juce::Rectangle textArea{shownTextWidth(font, text, area), area.getHeight()};
            fillUnderline(g, font, justification.appliedToRectangle(textArea, area));
        }
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (event.mouseWasClicked())
        {
            clicked_();
        }
    }

  private:
    std::function<LinkLook()> look_;
    std::function<void()> clicked_;
};

class ScaleBar::ChordTypeField final : public Component
{
  public:
    explicit ChordTypeField(ScaleBar& bar)
        : name_([&bar] { return bar.chordTypeLook(); }, [&bar] { bar.showColourMenu(); }),
          previous_("Previous chord type", iconPath(BinaryData::chevron_left_svg, BinaryData::chevron_left_svgSize),
                    kScaleBarButtonStyle),
          next_("Next chord type", iconPath(BinaryData::chevron_right_svg, BinaryData::chevron_right_svgSize),
                kScaleBarButtonStyle)
    {
        previous_.onClick = [&bar] { bar.stepColour(-1); };
        next_.onClick = [&bar] { bar.stepColour(1); };
        setHint(name_, {.label = kScaleLabel, .text = kChordTypeHint});
        setHint(previous_, {.label = kScaleLabel, .text = kPreviousTypeHint});
        setHint(next_, {.label = kScaleLabel, .text = kNextTypeHint});
        addAndMakeVisible(previous_);
        addAndMakeVisible(name_);
        addAndMakeVisible(next_);
    }

    void paint(juce::Graphics& g) override { fieldLookOf(*this).paintWell(g, getLocalBounds().toFloat()); }

    void resized() override
    {
        auto area = getLocalBounds();
        const auto buttonSize = widthForFont(*this, Metrics::kSmallButtonSize);
        previous_.setBounds(squareAt(area.removeFromLeft(buttonSize), buttonSize));
        next_.setBounds(squareAt(area.removeFromRight(buttonSize), buttonSize));
        name_.setBounds(FieldLook::wellArea(area.toFloat()).toNearestInt());
    }

  private:
    TextLink name_;
    IconButton previous_;
    IconButton next_;
};

ScaleBar::ScaleBar(Callbacks callbacks)
    : callbacks_(std::move(callbacks)),
      name_(std::make_unique<TextLink>([this] { return nameLook(); }, [this] { clickName(); })),
      play_("Play", playIcon(), kScaleBarButtonStyle), cards_(callbacks_.cards, kScaleBarChipSlots),
      chordType_(std::make_unique<ChordTypeField>(*this))
{
    play_.onClick = [this] { togglePlayback(); };
    showPlayButton();
    // Focus stays with the chord row, so typing commits when a chip lands and the keys act on the picked chord.
    leaveFocusAlone(play_);
    leaveFocusAlone(*chordType_);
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
    return widthForFont(*this, Metrics::kScaleChipHeight) + widthForFont(*this, Metrics::kGap);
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
            .colour = palette.bone,
            .justification = juce::Justification::centredLeft};
}

ScaleBar::LinkLook ScaleBar::chordTypeLook() const
{
    return {.font = textFont(*this),
            .text = colourText(model_.colour),
            .colour = paletteOf(*this).bone,
            .justification = juce::Justification::centred};
}

void ScaleBar::showColourMenu()
{
    auto menu = themedMenu(*this);
    for (const auto family : kColourFamilies)
    {
        menu.addSectionHeader(textOf(familyName(family)));
        for (const auto colour : kScaleColours)
        {
            if (familyOf(colour) == family)
            {
                menu.addItem(menuIdOf(colour), colourText(colour), true, colour == model_.colour);
            }
        }
    }
    menu.showMenuAsync(dropdownListOptions(*chordType_, menuIdOf(model_.colour)),
                       [safe = SafePointer(this)](const std::int32_t chosen)
                       {
                           if (safe != nullptr && chosen != 0)
                           {
                               safe->chooseColour(colourOfMenuId(chosen));
                           }
                       });
}

void ScaleBar::togglePlayback() const
{
    if (playing_)
    {
        if (callbacks_.stopped)
        {
            callbacks_.stopped();
        }
        return;
    }
    if (callbacks_.played)
    {
        callbacks_.played(model_.chips);
    }
}

void ScaleBar::clickName() const
{
    if (callbacks_.nameClicked)
    {
        callbacks_.nameClicked();
    }
}

void ScaleBar::chooseColour(const ScaleColour colour) const
{
    if (callbacks_.colourChosen)
    {
        callbacks_.colourChosen(colour);
    }
}

void ScaleBar::stepColour(const std::int32_t step) const
{
    chooseColour(steppedColour(model_.colour, step));
}

juce::Rectangle<std::int32_t> ScaleBar::contentArea() const
{
    return getLocalBounds().reduced(Metrics::kGutter, 0);
}

juce::Rectangle<std::int32_t> ScaleBar::playSlot() const
{
    return contentArea().withWidth(widthForFont(*this, Metrics::kSmallButtonSize));
}

juce::Rectangle<std::int32_t> ScaleBar::nameColumn() const
{
    return contentArea()
        .withLeft(playSlot().getRight() + widthForFont(*this, kPlayGap))
        .withWidth(widthForFont(*this, Metrics::kScaleNameWidth));
}

void ScaleBar::showPlaying(const bool playing)
{
    if (std::exchange(playing_, playing) != playing)
    {
        showPlayButton();
    }
}

void ScaleBar::showPlayButton()
{
    showPlayOrStop(play_, playing_);
    setHint(play_, {.label = kScaleLabel, .text = playing_ ? kStopHint : kPlayHint});
}

ScaleBar::TextAreas ScaleBar::textAreas() const
{
    const auto labelHeight = widthForFont(*this, Metrics::kScaleLabelLineHeight);
    const auto gap = widthForFont(*this, Metrics::kScaleLabelGap);
    const auto nameHeight = widthForFont(*this, Metrics::kScaleNameLineHeight);
    const auto column = nameColumn();
    auto lines = column.withSizeKeepingCentre(column.getWidth(), labelHeight + gap + nameHeight);
    return {.label = lines.removeFromTop(labelHeight).toFloat(), .name = lines.withTrimmedTop(gap).toFloat()};
}

void ScaleBar::resized()
{
    const auto nameArea = textAreas().name;
    const auto name = nameLook();
    name_->setBounds(nameArea.withWidth(shownTextWidth(name.font, name.text, nameArea)).getSmallestIntegerContainer());
    // Some colours give no chips for some scales, and the chord type field is then the only way back.
    const bool hasScale = model_.scaleName.has_value();
    chordType_->setVisible(hasScale);
    name_->setVisible(hasScale);
    play_.setVisible(hasScale && !model_.chips.empty());
    const auto buttonSize = widthForFont(*this, Metrics::kSmallButtonSize);
    play_.setBounds(squareAt(playSlot(), buttonSize));
    if (!hasScale)
    {
        cards_.setBounds({});
        return;
    }

    const auto gap = widthForFont(*this, kItemGap);
    auto area = contentArea().withLeft(nameColumn().getRight() + gap);

    const auto fieldWidth = widthForFont(*this, Metrics::kChordTypeFieldWidth);
    chordType_->setBounds(area.removeFromRight(fieldWidth)
                              .withSizeKeepingCentre(fieldWidth, widthForFont(*this, Metrics::kControlHeight)));
    area.removeFromRight(gap);

    cards_.setBounds(area.withSizeKeepingCentre(area.getWidth(), widthForFont(*this, Metrics::kScaleChipHeight)));
}

void ScaleBar::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintRaisedBar(g, palette, getLocalBounds().toFloat());

    const auto areas = textAreas();
    g.setFont(smallFont(*this));
    g.setColour(palette.parchment);
    g.drawText(labelTextOf(model_), areas.label, juce::Justification::centredLeft, false);

    g.setFont(textFont(*this));
    if (!model_.scaleName)
    {
        const auto noScaleArea = areas.name.withRight(static_cast<float>(contentArea().getRight()));
        g.drawText(kNoScaleText, noScaleArea, juce::Justification::centredLeft, true);
    }
    else if (model_.chips.empty() && !cards_.getBounds().isEmpty())
    {
        g.drawText(noChipsText(model_.colour), cards_.getBounds().toFloat(), juce::Justification::centredLeft, true);
    }
}

} // namespace guitarcomposer::plugin
