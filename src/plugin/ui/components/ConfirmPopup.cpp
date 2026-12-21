// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ConfirmPopup.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kButtonWidth = 88;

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
    setChoice(confirmation.choice);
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

void ConfirmPopup::setChoice(Component* const choice)
{
    if (choice_ != nullptr)
    {
        removeChildComponent(choice_);
    }
    choice_ = choice;
    if (choice_ != nullptr)
    {
        addAndMakeVisible(choice_);
    }
}

void ConfirmPopup::close()
{
    onConfirm_ = nullptr;
    setChoice(nullptr);
    ModalPopup::close();
}

ConfirmPopup::Layout ConfirmPopup::layout() const
{
    const auto font = textFont(*this);
    const std::int32_t padding = scaledToFont(*this, Metrics::kDialogPadding);
    const std::int32_t controlHeight = scaledToFont(*this, Metrics::kControlHeight);
    const std::int32_t buttonsWidth = 2 * scaledToFont(*this, kButtonWidth) + Metrics::kGap;
    const std::int32_t width = std::min(std::max(textWidth(font, message_), buttonsWidth) + 2 * padding, getWidth());
    const std::int32_t textHeight = juce::roundToInt(font.getHeight());
    const std::int32_t gutter = scaledToFont(*this, Metrics::kGutter);
    const std::int32_t choiceHeight = choice_ != nullptr ? gutter + controlHeight : 0;
    Layout layout;
    layout.box = getLocalBounds().withSizeKeepingCentre(width, 3 * padding + textHeight + choiceHeight + controlHeight);
    auto rows = layout.box.reduced(padding);
    layout.message = rows.removeFromTop(textHeight);
    if (choice_ != nullptr)
    {
        rows.removeFromTop(gutter);
        layout.choice = rows.removeFromTop(controlHeight);
    }
    layout.buttons = rows.removeFromBottom(controlHeight);
    return layout;
}

juce::Rectangle<std::int32_t> ConfirmPopup::dialogArea() const
{
    return layout().box;
}

void ConfirmPopup::resized()
{
    const auto rows = layout();
    if (choice_ != nullptr)
    {
        choice_->setBounds(rows.choice);
    }
    auto buttons = rows.buttons;
    const std::int32_t buttonWidth = scaledToFont(*this, kButtonWidth);
    cancel_.setBounds(buttons.removeFromRight(buttonWidth));
    buttons.removeFromRight(Metrics::kGap);
    action_.setBounds(buttons.removeFromRight(buttonWidth));
}

void ConfirmPopup::paint(juce::Graphics& g)
{
    ModalPopup::paint(g);
    const auto& palette = paletteOf(*this);
    const auto rows = layout();
    paintPopupShadow(g, palette, rows.box.toFloat());
    paintPopupBox(g, palette, rows.box.toFloat());
    g.setColour(palette.text);
    g.setFont(textFont(*this));
    g.drawText(message_, rows.message, juce::Justification::centredLeft, true);
}

bool ConfirmPopup::dialogKeyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey)
    {
        confirm();
        return true;
    }
    return false;
}

} // namespace guitarcomposer::plugin
