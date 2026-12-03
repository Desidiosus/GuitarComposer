// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SiblingShadow.h"

#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

SiblingShadow::SiblingShadow(Component& caster, const ShadowStyle style, Shape shape)
    : caster_(caster), style_(style), shape_(std::move(shape))
{
    setInterceptsMouseClicks(false, false);
    setAccessible(false);
    caster_.addComponentListener(this);
}

SiblingShadow::~SiblingShadow()
{
    caster_.removeComponentListener(this);
}

void SiblingShadow::paint(juce::Graphics& g)
{
    const auto shape = shape_ ? shape_() : caster_.getLocalBounds();
    style_.paint(g, paletteOf(*this), getLocalArea(&caster_, shape).toFloat());
}

void SiblingShadow::componentMovedOrResized(Component&, bool, bool)
{
    follow();
}

void SiblingShadow::componentBroughtToFront(Component&)
{
    follow();
}

void SiblingShadow::componentVisibilityChanged(Component&)
{
    follow();
}

void SiblingShadow::componentParentHierarchyChanged(Component&)
{
    follow();
}

void SiblingShadow::follow()
{
    auto* parent = caster_.getParentComponent();
    if (parent == nullptr)
    {
        if (auto* oldParent = getParentComponent())
        {
            oldParent->removeChildComponent(this);
        }
        return;
    }
    if (parent != getParentComponent())
    {
        parent->addChildComponent(this);
    }
    setBounds(style_.areaAround(caster_.getBounds().toFloat()).getSmallestIntegerContainer());
    toBehind(&caster_);
    setVisible(caster_.isVisible());
}

} // namespace guitarcomposer::plugin
