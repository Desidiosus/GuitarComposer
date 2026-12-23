// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RepeatCount.h"

#include "engine/progression/ChordSlot.h"
#include "plugin/Utf8Text.h"
#include "plugin/chords/RepeatHint.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <format>
#include <memory>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kTimesSign = "×";
constexpr auto kPlayText = "Play";
constexpr auto kTimesText = "times";
const juce::String kStepperHint{std::format("Type or step how many times it plays, from {} to {}.",
                                            progression::kMinPassCount, progression::kMaxPassCount)};

class PassCountEditor final : public juce::Component
{
  public:
    PassCountEditor(std::unique_ptr<NumberStepper> stepper, const juce::Component& scaledBy)
        : stepper_(std::move(stepper)), font_(textFont(scaledBy)), playWidth_(textWidth(font_, kPlayText)),
          timesWidth_(textWidth(font_, kTimesText))
    {
        const auto gap = scaledToFont(scaledBy, Metrics::kRepeatCountLabelGap);
        const auto stepperSize = NumberStepper::preferredSizeFor(scaledBy);
        stepper_->setBounds(playWidth_ + gap, 0, stepperSize.x, stepperSize.y);
        addAndMakeVisible(*stepper_);
        setSize(playWidth_ + gap + stepperSize.x + gap + timesWidth_, stepperSize.y);
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(paletteOf(*this).text);
        g.setFont(font_);
        const auto area = getLocalBounds();
        g.drawText(kPlayText, area.withWidth(playWidth_), juce::Justification::centredLeft, false);
        g.drawText(kTimesText, area.withTrimmedLeft(area.getWidth() - timesWidth_), juce::Justification::centredRight,
                   false);
    }

  private:
    std::unique_ptr<NumberStepper> stepper_;
    juce::Font font_;
    std::int32_t playWidth_;
    std::int32_t timesWidth_;
};

} // namespace

RepeatCount::RepeatCount(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    setInterceptsMouseClicks(false, false);
}

RepeatCount::~RepeatCount()
{
    closePopup();
}

void RepeatCount::setPassCount(const std::int32_t passCount)
{
    passCount_ = passCount;
    if (stepper_ != nullptr)
    {
        stepper_->setValue(passCount);
    }
    repaint();
}

void RepeatCount::closePopup()
{
    if (popup_ != nullptr)
    {
        popup_->close();
    }
}

bool RepeatCount::isDisplayed() const
{
    return passCount_ > progression::kMinPassCount && popup_ == nullptr;
}

juce::Font RepeatCount::font() const
{
    return scaledFont(*this, Metrics::kStatusFontSize, FontWeight::Bold);
}

juce::String RepeatCount::countText() const
{
    return textOf(kTimesSign) + juce::String(passCount_);
}

std::int32_t RepeatCount::preferredWidth() const
{
    return textWidth(font(), countText()) + 2 * scaledToFont(*this, Metrics::kRepeatCountPadding);
}

void RepeatCount::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    g.setColour(palette.text);
    g.setFont(font());
    g.drawText(countText(), getLocalBounds(), juce::Justification::centred, false);
}

void RepeatCount::openPopup(juce::Component& anchor, const juce::Rectangle<std::int32_t> endSign)
{
    if (popup_ != nullptr)
    {
        return;
    }
    if (callbacks_.onOpen)
    {
        callbacks_.onOpen();
    }
    auto stepper =
        std::make_unique<NumberStepper>(progression::kMinPassCount, progression::kMaxPassCount, StepReport::AtOnce);
    stepper->setValue(passCount_);
    stepper_ = stepper.get();
    stepper->onChange = [this](const std::int32_t passCount)
    {
        if (passCount != passCount_ && callbacks_.onPassCountChange)
        {
            callbacks_.onPassCountChange(passCount);
        }
    };
    auto editor = std::make_unique<PassCountEditor>(std::move(stepper), *this);
    popup_ = &FieldPopup::openOver(std::move(editor), anchor, endSign,
                                   [this]
                                   {
                                       popup_ = nullptr;
                                       if (callbacks_.onClose)
                                       {
                                           callbacks_.onClose();
                                       }
                                   });
    setHint(*popup_, {.label = kRepeatLabel, .text = kStepperHint});
}

} // namespace guitarcomposer::plugin
