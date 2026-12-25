// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/FieldPopup.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/PopupArrowPath.h"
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
    auto* popup = new FieldPopup(std::move(content), field, UnderField{.edge = edge, .gap = gap}, std::move(onClose));
    popup->enterModalState(true, nullptr, true);
    return *popup;
}

FieldPopup& FieldPopup::openOver(std::unique_ptr<Component> content, Component& anchor,
                                 const juce::Rectangle<std::int32_t> target, std::function<void()> onClose)
{
    auto* popup = new FieldPopup(std::move(content), anchor, OverTarget{.target = target}, std::move(onClose));
    popup->enterModalState(true, nullptr, true);
    return *popup;
}

std::int32_t FieldPopup::contentWidthFor(const Component& field)
{
    return field.getWidth() - 2 * kContentInset;
}

FieldPopup::FieldPopup(std::unique_ptr<Component> content, Component& field, const Placement placement,
                       std::function<void()> onClose)
    : content_(std::move(content)), field_(&field), focusBeforeOpening_(getCurrentlyFocusedComponent()),
      placement_(placement), onClose_(std::move(onClose))
{
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    addAndMakeVisible(*content_);
    popupHostOf(field).addChildComponent(this);
    place();
}

FieldPopup::~FieldPopup()
{
    reportClose();
}

void FieldPopup::place()
{
    if (field_ == nullptr)
    {
        return;
    }
    const auto& host = *getParentComponent();
    const std::int32_t width = content_->getWidth() + 2 * kContentInset;
    const std::int32_t height = content_->getHeight() + 2 * kContentInset;
    const auto window = popupRectOf(host.getLocalBounds());
    if (const auto* under = std::get_if<UnderField>(&placement_))
    {
        const auto field = popupRectOf(host.getLocalArea(field_, field_->getLocalBounds()));
        setBounds(rectangleOf(placeUnderField(field, width, height, under->edge, under->gap, window)));
        body_ = getLocalBounds();
        return;
    }
    const auto target = popupRectOf(host.getLocalArea(field_, std::get<OverTarget>(placement_).target));
    const auto body = placeOverField(target, width, height, Metrics::kPopupArrowHeight, window);
    arrow_ = arrowTowards(target, body, Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart);
    const auto bodyArea = rectangleOf(body);
    const auto bounds = arrow_->pointsDown ? bodyArea.withBottom(bodyArea.getBottom() + Metrics::kPopupArrowHeight)
                                           : bodyArea.withTop(bodyArea.getY() - Metrics::kPopupArrowHeight);
    body_ = bodyArea - bounds.getPosition();
    setBounds(bounds);
}

void FieldPopup::close()
{
    exitModalState();
    setVisible(false);
    restoreFocus(focusBeforeOpening_);
    reportClose();
}

void FieldPopup::reportClose()
{
    if (const auto onClose = std::exchange(onClose_, {}))
    {
        onClose();
    }
}

void FieldPopup::resized()
{
    content_->setTopLeftPosition(body_.getPosition() + juce::Point(kContentInset, kContentInset));
}

void FieldPopup::parentSizeChanged()
{
    place();
}

void FieldPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintPopupBox(g, palette, body_.toFloat());
    if (arrow_)
    {
        paintPopupBody(g, palette, popupArrowPath(body_.toFloat(), *arrow_));
    }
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
