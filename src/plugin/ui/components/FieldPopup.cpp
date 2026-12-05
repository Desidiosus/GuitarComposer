// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/FieldPopup.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/PopupRectOf.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kContentInset = Metrics::kPopupInset + static_cast<std::int32_t>(Metrics::kOutlineWidth);

} // namespace

FieldPopup& FieldPopup::open(std::unique_ptr<Component> content, Component& field, const PopupEdge edge,
                             const std::int32_t gap, std::function<void()> onClose)
{
    auto* popup = new FieldPopup(std::move(content), field, edge, gap, std::move(onClose));
    popup->enterModalState(true, nullptr, true);
    return *popup;
}

std::int32_t FieldPopup::contentWidthFor(const Component& field)
{
    return field.getWidth() - 2 * kContentInset;
}

FieldPopup::FieldPopup(std::unique_ptr<Component> content, Component& field, const PopupEdge edge,
                       const std::int32_t gap, std::function<void()> onClose)
    : content_(std::move(content)), field_(&field), focusBeforeOpening_(getCurrentlyFocusedComponent()), edge_(edge),
      gap_(gap), onClose_(std::move(onClose))
{
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    addAndMakeVisible(*content_);
    popupHostOf(field).addChildComponent(this);
    place();
}

void FieldPopup::place()
{
    if (field_ == nullptr)
    {
        return;
    }
    const auto& host = *getParentComponent();
    const auto field = popupRectOf(host.getLocalArea(field_, field_->getLocalBounds()));
    const std::int32_t width = content_->getWidth() + 2 * kContentInset;
    const std::int32_t height = content_->getHeight() + 2 * kContentInset;
    const auto bounds = placeUnderField(field, width, height, edge_, gap_, popupRectOf(host.getLocalBounds()));
    setBounds(rectangleOf(bounds));
}

void FieldPopup::close()
{
    exitModalState();
    setVisible(false);
    if (focusBeforeOpening_ != nullptr && focusBeforeOpening_->isShowing())
    {
        focusBeforeOpening_->grabKeyboardFocus();
    }
    if (onClose_)
    {
        onClose_();
    }
}

void FieldPopup::resized()
{
    content_->setTopLeftPosition(kContentInset, kContentInset);
}

void FieldPopup::parentSizeChanged()
{
    place();
}

void FieldPopup::paint(juce::Graphics& g)
{
    juce::Path body;
    body.addRoundedRectangle(getLocalBounds().toFloat().reduced(Metrics::kOutlineWidth / 2), Metrics::kCornerRadius);
    paintPopupBody(g, paletteOf(*this), body);
}

bool FieldPopup::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }
    return false;
}

bool FieldPopup::isMouseOverField() const
{
    return field_ != nullptr && field_->getLocalBounds().contains(field_->getMouseXYRelative());
}

void FieldPopup::inputAttemptWhenModal()
{
    if (isMouseOverField())
    {
        closeWithoutReopening();
        return;
    }
    close();
}

void FieldPopup::closeWithoutReopening()
{
    juce::MessageManager::callAsync(
        [popup = SafePointer(this)]
        {
            if (popup != nullptr)
            {
                popup->close();
            }
        });
}

} // namespace guitarcomposer::plugin
