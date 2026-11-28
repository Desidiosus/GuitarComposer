// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ConfirmPopup.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kButtonWidth = 88;
constexpr float kFocusRingGap = 2.0f;
constexpr float kFocusRingWidth = 1.5f;

} // namespace

ConfirmPopup::ConfirmPopup()
{
    action_.onClick = [this] { confirm(); };
    cancel_.onClick = [this] { close(); };
    addAndMakeVisible(action_);
    addAndMakeVisible(cancel_);
}

void ConfirmPopup::parentSizeChanged()
{
    if (isVisible())
    {
        setBounds(getParentComponent()->getLocalBounds());
    }
}

void ConfirmPopup::confirm()
{
    const auto confirmed = std::move(onConfirm_);
    close();
    if (confirmed)
    {
        confirmed();
    }
}

void ConfirmPopup::show(const Component& anchor, Confirmation confirmation, std::function<void()> onConfirm)
{
    auto& host = popupHostOf(anchor);
    message_ = std::move(confirmation.message);
    action_.setButtonText(confirmation.action);
    onConfirm_ = std::move(onConfirm);
    if (getParentComponent() != &host)
    {
        host.addChildComponent(this);
    }
    setBounds(host.getLocalBounds());
    showOnTop();
    resized();
    repaint();
}

void ConfirmPopup::close()
{
    onConfirm_ = nullptr;
    ModalPopup::close();
}

juce::Rectangle<std::int32_t> ConfirmPopup::dialogArea() const
{
    const auto font = textFont(*this);
    const std::int32_t padding = widthForFont(*this, Metrics::kDialogPadding);
    const std::int32_t buttonWidth = widthForFont(*this, kButtonWidth);
    const std::int32_t buttonsWidth = 2 * buttonWidth + Metrics::kGap;
    const std::int32_t width = std::max(textWidth(font, message_), buttonsWidth) + 2 * padding;
    const std::int32_t height =
        3 * padding + juce::roundToInt(font.getHeight()) + widthForFont(*this, Metrics::kControlHeight);
    return getLocalBounds().withSizeKeepingCentre(std::min(width, getWidth()), height);
}

void ConfirmPopup::resized()
{
    const std::int32_t padding = widthForFont(*this, Metrics::kDialogPadding);
    auto buttons = dialogArea().reduced(padding).removeFromBottom(widthForFont(*this, Metrics::kControlHeight));
    const std::int32_t buttonWidth = widthForFont(*this, kButtonWidth);
    cancel_.setBounds(buttons.removeFromRight(buttonWidth));
    buttons.removeFromRight(Metrics::kGap);
    action_.setBounds(buttons.removeFromRight(buttonWidth));
}

void ConfirmPopup::paint(juce::Graphics& g)
{
    ModalPopup::paint(g);
    const auto& palette = paletteOf(*this);
    const auto box = dialogArea();
    g.setColour(palette.raised);
    g.fillRoundedRectangle(box.toFloat(), Metrics::kCornerRadius);
    g.setColour(palette.outline);
    g.drawRoundedRectangle(box.toFloat().reduced(Metrics::kOutlineWidth / 2), Metrics::kCornerRadius,
                           Metrics::kOutlineWidth);
    const std::int32_t padding = widthForFont(*this, Metrics::kDialogPadding);
    const auto font = textFont(*this);
    g.setColour(palette.text);
    g.setFont(font);
    g.drawText(message_, box.reduced(padding).removeFromTop(juce::roundToInt(font.getHeight())),
               juce::Justification::centredLeft, true);
    paintFocusRing(g);
}

void ConfirmPopup::paintFocusRing(juce::Graphics& g) const
{
    for (const auto* button : {&action_, &cancel_})
    {
        if (button->hasKeyboardFocus(false))
        {
            g.setColour(paletteOf(*this).selection);
            g.drawRoundedRectangle(button->getBounds().toFloat().expanded(kFocusRingGap), Metrics::kCornerRadius,
                                   kFocusRingWidth);
        }
    }
}

void ConfirmPopup::focusOfChildComponentChanged(FocusChangeType)
{
    repaint(dialogArea());
}

bool ConfirmPopup::dialogKeyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey)
    {
        cancel_.hasKeyboardFocus(false) ? close() : confirm();
        return true;
    }
    if (key.getKeyCode() == juce::KeyPress::tabKey)
    {
        (action_.hasKeyboardFocus(false) ? cancel_ : action_).grabKeyboardFocus();
        return true;
    }
    return false;
}

} // namespace guitarcomposer::plugin
