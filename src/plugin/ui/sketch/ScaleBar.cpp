// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ScaleBar.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/ChordColours.h"

#include <algorithm>
#include <initializer_list>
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
constexpr auto kChipHint = "Click to play. Drag onto the chords to add it.";
constexpr auto kChipTypeText = "Triads";
constexpr auto kChipTypeHint = "More chord types come later.";

constexpr std::int32_t kItemGap = 10;
constexpr std::int32_t kChipGap = 4;
constexpr std::int32_t kChipTextInset = 8;
constexpr std::int32_t kTagPadding = 8;
constexpr std::int32_t kDragThreshold = 4;
constexpr float kTagLineWidth = 1.0f;
constexpr float kUnderlineGap = 1.0f;
constexpr float kUnderlineThickness = 1.0f;
constexpr float kNameFontHeight = 15.0f;
constexpr float kTagHeightPerFontHeight = 1.6f;
constexpr float kChipCornerRadius = 4.0f;
constexpr float kChipHoverBrightness = 0.15f;
constexpr IconButtonStyle kBarButtonStyle{.cornerRadius = Metrics::kCornerRadius, .iconScale = 0.55f};

const char* hintTextOf(const ScaleBar::Model& model)
{
    if (!model.scaleName)
    {
        return kNoScaleHint;
    }
    return model.detected ? kDetectedHint : kPickedHint;
}

juce::Rectangle<std::int32_t> squareAt(const juce::Rectangle<std::int32_t> column, const std::int32_t size)
{
    return column.withSizeKeepingCentre(size, size);
}

} // namespace

class ScaleBar::Chip final : public Component
{
  public:
    Chip(ScaleBar& bar, const std::size_t index) : bar_(bar), index_(index)
    {
        setRepaintsOnMouseActivity(true);
        showChip();
    }

    void showChip()
    {
        setHint(*this, {.label = textOf(chip().name), .text = kChipHint});
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto [fill, name, numeral] = chordColours(paletteOf(*this), chip().fit);
        auto area = getLocalBounds().toFloat();
        g.setColour(isMouseOver() ? fill.brighter(kChipHoverBrightness) : fill);
        g.fillRoundedRectangle(area, kChipCornerRadius);

        area = area.reduced(static_cast<float>(widthForFont(*this, kChipTextInset)),
                            static_cast<float>(widthForFont(*this, Metrics::kTwoLineInset)));
        const auto nameArea = area.removeFromTop(area.getHeight() / 2.0f);
        g.setColour(name);
        g.setFont(textFont(*this).boldened());
        g.drawText(textOf(chip().name), nameArea, juce::Justification::centredLeft, true);
        g.setColour(numeral);
        g.setFont(fontOfHeight(*this, Metrics::kNumeralFontHeight));
        g.drawText(textOf(chip().numeral), area, juce::Justification::centredLeft, true);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        if (bar_.callbacks_.chipClicked)
        {
            bar_.callbacks_.chipClicked(chip());
        }
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (event.getDistanceFromDragStart() < kDragThreshold)
        {
            return;
        }
        if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this);
            container != nullptr && !container->isDragAndDropActive())
        {
            // Start the drag before dragStarted, which may commit typing and change the chips.
            container->startDragging(kScaleChipDragDescription, this);
            if (bar_.callbacks_.dragStarted)
            {
                bar_.callbacks_.dragStarted(chip());
            }
            // Repeated drag events let the chord row keep scrolling while the pointer rests at its edge.
            beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
        }
    }

  private:
    [[nodiscard]] const ScaleChip& chip() const { return bar_.model_.chips[index_]; }

    ScaleBar& bar_;
    std::size_t index_;
};

class ScaleBar::Name final : public juce::Component
{
  public:
    explicit Name(ScaleBar& bar) : bar_(bar)
    {
        setRepaintsOnMouseActivity(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& palette = paletteOf(*this);
        const auto font = bar_.nameFont();
        const auto text = bar_.nameText();
        const auto area = getLocalBounds().toFloat();
        g.setFont(font);
        g.setColour(bar_.model_.scaleName ? palette.text : palette.dimText);
        g.drawText(text, area, juce::Justification::centredLeft, true);
        if (isMouseOver())
        {
            const auto underlineY = area.getCentreY() + font.getDescent() + kUnderlineGap;
            g.fillRect(area.getX(), underlineY, std::min(static_cast<float>(textWidth(font, text)), area.getWidth()),
                       kUnderlineThickness);
        }
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (event.mouseWasClicked() && bar_.callbacks_.nameClicked)
        {
            bar_.callbacks_.nameClicked();
        }
    }

  private:
    ScaleBar& bar_;
};

ScaleBar::ScaleBar(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), name_(std::make_unique<Name>(*this)),
      play_("Play", iconPath(BinaryData::play_arrow_svg, BinaryData::play_arrow_svgSize), kBarButtonStyle),
      chipType_({}, kChipTypeText),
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
    for (auto* typeControl : std::initializer_list<juce::Component*>{&chipType_, &previousType_, &nextType_})
    {
        setHint(*typeControl, {.label = kScaleLabel, .text = kChipTypeHint});
        addChildComponent(*typeControl);
    }
    chipType_.setJustificationType(juce::Justification::centred);
    // Focus stays with the chord row, so typing commits when a chip lands and the keys act on the picked chord.
    for (auto* button : {&play_, &previousType_, &nextType_})
    {
        button->setWantsKeyboardFocus(false);
    }
    previousType_.setEnabled(false);
    nextType_.setEnabled(false);
    addChildComponent(play_);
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
    const bool chipsChanged = model.chips != model_.chips;
    model_ = std::move(model);
    updateHint();
    if (chipsChanged)
    {
        showChips();
    }
    resized();
    repaint();
    name_->repaint();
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
    return model_.scaleName ? juce::String::fromUTF8(model_.scaleName->c_str()) : juce::String(kNoScaleText);
}

// Deleting the dragged chip would cancel its drag, so spare chips are hidden and kept.
void ScaleBar::showChips()
{
    while (chips_.size() < model_.chips.size())
    {
        chips_.push_back(std::make_unique<Chip>(*this, chips_.size()));
        addChildComponent(*chips_.back());
    }
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        const bool shown = index < model_.chips.size();
        if (shown)
        {
            chips_[index]->showChip();
        }
        chips_[index]->setVisible(shown);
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
    const bool hasChips = !model_.chips.empty();
    for (auto* control : std::initializer_list<juce::Component*>{&play_, &chipType_, &previousType_, &nextType_})
    {
        control->setVisible(hasChips);
    }
    if (!hasChips)
    {
        return;
    }

    const auto textRight = text.tag.isEmpty() ? text.name.getRight() : text.tag.getRight();
    const auto gap = widthForFont(*this, kItemGap);
    const auto buttonSize = widthForFont(*this, Metrics::kSmallButtonSize);
    auto area = getLocalBounds().withLeft(juce::roundToInt(textRight) + gap);
    area.removeFromRight(widthForFont(*this, Metrics::kTextInset));

    nextType_.setBounds(squareAt(area.removeFromRight(buttonSize), buttonSize));
    area.removeFromRight(widthForFont(*this, kChipGap));
    previousType_.setBounds(squareAt(area.removeFromRight(buttonSize), buttonSize));
    const auto font = fontOfHeight(*this, Metrics::kStatusFontHeight);
    chipType_.setFont(font);
    chipType_.setColour(juce::Label::textColourId, paletteOf(*this).dimText);
    chipType_.setBounds(area.removeFromRight(textWidth(font, kChipTypeText) + 2 * widthForFont(*this, Metrics::kGap)));
    area.removeFromRight(gap);

    play_.setBounds(squareAt(area.removeFromLeft(buttonSize), buttonSize));
    area.removeFromLeft(gap);

    layOutChips(area.reduced(0, widthForFont(*this, Metrics::kGap) / 2));
}

void ScaleBar::layOutChips(const juce::Rectangle<std::int32_t> chipArea)
{
    const auto chipGap = widthForFont(*this, kChipGap);
    const auto count = static_cast<std::int32_t>(model_.chips.size());
    const auto span = chipArea.getWidth() + chipGap;
    for (std::int32_t index = 0; index < count; ++index)
    {
        const auto left = chipArea.getX() + span * index / count;
        const auto right = chipArea.getX() + span * (index + 1) / count - chipGap;
        chips_[static_cast<std::size_t>(index)]->setBounds(chipArea.withLeft(left).withRight(right));
    }
}

void ScaleBar::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    fillPanel(g, *this, getLocalBounds().toFloat());

    const auto areas = textAreas();
    g.setFont(textFont(*this));
    g.setColour(palette.dimText);
    g.drawText(kScaleLabel, areas.label, juce::Justification::centredLeft, false);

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
