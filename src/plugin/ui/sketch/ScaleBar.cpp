// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ScaleBar.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kScaleLabel = "Scale";
constexpr auto kDetectedTag = "Detected";
constexpr auto kNoScaleText = "No scale yet: add a chord or pick one in the Scales tab";
constexpr auto kDetectedHint = "Worked out from the chords.";
constexpr auto kPickedHint = "The scale the song uses.";
constexpr auto kNoScaleHint = "Add a chord to work out the scale, or pick one in the Scales tab.";
constexpr auto kNameHint = "Click to see the scales that match.";
constexpr auto kNoScaleNameHint = "Click to pick a scale in the Scales tab.";
constexpr auto kPlayHint = "Play the scale's chords.";
constexpr auto kChipTypeHint = "Click to pick a chord type.";
constexpr auto kPreviousTypeHint = "Show the previous chord type.";
constexpr auto kNextTypeHint = "Show the next chord type.";

constexpr std::int32_t kItemGap = 10;
constexpr std::int32_t kTypeButtonGap = 4;
// Fits the extension names. Inversion names end in an ellipsis.
constexpr std::int32_t kChipTypeTextWidth = 56;
constexpr std::int32_t kTagPadding = 8;
constexpr float kTagLineWidth = 1.0f;
constexpr float kUnderlineGap = 1.0f;
constexpr float kUnderlineThickness = 1.0f;
constexpr float kNameFontHeight = 15.0f;
constexpr float kTagHeightPerFontHeight = 1.6f;
constexpr IconButtonStyle kBarButtonStyle{.cornerRadius = Metrics::kCornerRadius, .iconScale = 0.95f};

juce::String colourText(const ScaleColour colour)
{
    return juce::String(std::string(colourName(colour)));
}

juce::String noChipsText(const ScaleColour colour)
{
    return "This scale has no " + colourText(colour) + ".";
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
        const auto [font, text, colour, justification, inset] = look_();
        const auto area = getLocalBounds().reduced(inset, 0).toFloat();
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

ScaleBar::ScaleBar(Callbacks callbacks)
    : callbacks_(std::move(callbacks)),
      name_(std::make_unique<TextLink>([this] { return nameLook(); }, [this] { clickName(); })),
      play_("Play", iconPath(BinaryData::play_arrow_svg, BinaryData::play_arrow_svgSize), kBarButtonStyle),
      cards_(callbacks_.cards),
      chipType_(std::make_unique<TextLink>([this] { return chipTypeLook(); }, [this] { showColourMenu(); })),
      previousType_("Previous chord type", iconPath(BinaryData::chevron_left_svg, BinaryData::chevron_left_svgSize),
                    kBarButtonStyle),
      nextType_("Next chord type", iconPath(BinaryData::chevron_right_svg, BinaryData::chevron_right_svgSize),
                kBarButtonStyle)
{
    play_.onClick = [this]
    {
        if (callbacks_.played)
        {
            callbacks_.played(model_.chips);
        }
    };
    setHint(play_, {.label = kScaleLabel, .text = kPlayHint});
    previousType_.onClick = [this] { chooseColour(steppedColour(model_.colour, -1)); };
    nextType_.onClick = [this] { chooseColour(steppedColour(model_.colour, 1)); };
    setHint(previousType_, {.label = kScaleLabel, .text = kPreviousTypeHint});
    setHint(nextType_, {.label = kScaleLabel, .text = kNextTypeHint});
    setHint(*chipType_, {.label = kScaleLabel, .text = kChipTypeHint});
    for (auto* control : colourControls())
    {
        addChildComponent(*control);
    }
    // Focus stays with the chord row, so typing commits when a chip lands and the keys act on the picked chord.
    for (auto* button : {&play_, &previousType_, &nextType_})
    {
        button->setWantsKeyboardFocus(false);
    }
    addChildComponent(play_);
    addAndMakeVisible(cards_);
    addAndMakeVisible(*name_);
    updateHint();
}

ScaleBar::~ScaleBar() = default;

std::array<juce::Component*, 3> ScaleBar::colourControls()
{
    return {chipType_.get(), &previousType_, &nextType_};
}

void ScaleBar::setModel(Model model)
{
    if (model == model_)
    {
        return;
    }
    const bool chipsChanged = model.chips != model_.chips;
    model_ = std::move(model);
    updateHint();
    if (chipsChanged)
    {
        cards_.setChips(model_.chips);
    }
    resized();
    repaint();
    name_->repaint();
    chipType_->repaint();
}

std::int32_t ScaleBar::preferredHeight() const
{
    return widthForFont(*this, Metrics::kTwoLineControlHeight) + widthForFont(*this, Metrics::kGap);
}

void ScaleBar::updateHint()
{
    setHint(*this, {.label = kScaleLabel, .text = hintTextOf(model_)});
    setHint(*name_, {.label = kScaleLabel, .text = model_.scaleName ? kNameHint : kNoScaleNameHint});
}

juce::Font ScaleBar::nameFont() const
{
    return model_.scaleName ? fontOfHeight(*this, kNameFontHeight).boldened() : textFont(*this);
}

juce::String ScaleBar::nameText() const
{
    return model_.scaleName ? textOf(*model_.scaleName) : juce::String(kNoScaleText);
}

ScaleBar::LinkLook ScaleBar::nameLook() const
{
    const auto& palette = paletteOf(*this);
    return {.font = nameFont(),
            .text = nameText(),
            .colour = model_.scaleName ? palette.text : palette.dimText,
            .justification = juce::Justification::centredLeft};
}

ScaleBar::LinkLook ScaleBar::chipTypeLook() const
{
    return {.font = fontOfHeight(*this, Metrics::kStatusFontHeight),
            .text = colourText(model_.colour),
            .colour = paletteOf(*this).dimText,
            .justification = juce::Justification::centred,
            .inset = widthForFont(*this, Metrics::kGap)};
}

void ScaleBar::showColourMenu()
{
    juce::PopupMenu menu;
    for (const auto family : kColourFamilies)
    {
        juce::PopupMenu colours;
        for (const auto colour : kScaleColours)
        {
            if (familyOf(colour) == family)
            {
                colours.addItem(menuIdOf(colour), colourText(colour), true, colour == model_.colour);
            }
        }
        menu.addSubMenu(juce::String(std::string(familyName(family))), colours, true, nullptr,
                        familyOf(model_.colour) == family);
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(chipType_.get()),
                       [safe = SafePointer(this)](const std::int32_t chosen)
                       {
                           if (safe != nullptr && chosen != 0)
                           {
                               safe->chooseColour(colourOfMenuId(chosen));
                           }
                       });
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

ScaleBar::TextAreas ScaleBar::textAreas() const
{
    TextAreas areas;
    auto area = getLocalBounds().toFloat();
    area.removeFromLeft(static_cast<float>(widthForFont(*this, Metrics::kTextInset)));
    const auto gap = static_cast<float>(widthForFont(*this, kItemGap));

    areas.label = area.removeFromLeft(static_cast<float>(textWidth(textFont(*this), kScaleLabel)));
    area.removeFromLeft(gap);
    areas.name = area.removeFromLeft(std::min(static_cast<float>(textWidth(nameFont(), nameText())), area.getWidth()));
    if (model_.scaleName && model_.detected)
    {
        area.removeFromLeft(gap);
        const auto tagFont = smallFont(*this);
        const auto tagWidth =
            static_cast<float>(textWidth(tagFont, kDetectedTag) + 2 * widthForFont(*this, kTagPadding));
        areas.tag = area.removeFromLeft(tagWidth).withSizeKeepingCentre(tagWidth,
                                                                        tagFont.getHeight() * kTagHeightPerFontHeight);
    }
    return areas;
}

void ScaleBar::resized()
{
    const auto text = textAreas();
    name_->setBounds(text.name.getSmallestIntegerContainer());
    // Some colours give no chips for some scales, and the colour controls are then the only way back.
    const bool hasScale = model_.scaleName.has_value();
    for (auto* control : colourControls())
    {
        control->setVisible(hasScale);
    }
    play_.setVisible(hasScale && !model_.chips.empty());
    if (!hasScale)
    {
        cards_.setBounds({});
        return;
    }

    const auto textRight = text.tag.isEmpty() ? text.name.getRight() : text.tag.getRight();
    const auto gap = widthForFont(*this, kItemGap);
    const auto buttonSize = widthForFont(*this, Metrics::kSmallButtonSize);
    auto area = getLocalBounds().withLeft(juce::roundToInt(textRight) + gap);
    area.removeFromRight(widthForFont(*this, Metrics::kTextInset));

    nextType_.setBounds(squareAt(area.removeFromRight(buttonSize), buttonSize));
    area.removeFromRight(widthForFont(*this, kTypeButtonGap));
    previousType_.setBounds(squareAt(area.removeFromRight(buttonSize), buttonSize));
    chipType_->setBounds(area.removeFromRight(widthForFont(*this, kChipTypeTextWidth + 2 * Metrics::kGap)));
    area.removeFromRight(gap);

    play_.setBounds(squareAt(area.removeFromLeft(buttonSize), buttonSize));
    area.removeFromLeft(gap);

    cards_.setBounds(area.reduced(0, widthForFont(*this, Metrics::kGap) / 2));
}

void ScaleBar::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    fillPanel(g, *this, getLocalBounds().toFloat());

    const auto areas = textAreas();
    g.setFont(textFont(*this));
    g.setColour(palette.dimText);
    g.drawText(kScaleLabel, areas.label, juce::Justification::centredLeft, false);

    if (model_.chips.empty() && !cards_.getBounds().isEmpty())
    {
        g.drawText(noChipsText(model_.colour), cards_.getBounds().toFloat(), juce::Justification::centredLeft, true);
    }

    if (areas.tag.isEmpty())
    {
        return;
    }

    g.setColour(palette.outline);
    g.drawRoundedRectangle(areas.tag, areas.tag.getHeight() / 2.0f, kTagLineWidth);
    g.setFont(smallFont(*this));
    g.setColour(palette.dimText);
    g.drawText(kDetectedTag, areas.tag, juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
