// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Depth.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct ShadowStyle
{
    juce::Rectangle<float> (*areaAround)(juce::Rectangle<float> shape);
    void (*paint)(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> shape);
};

inline constexpr ShadowStyle kPopupShadowStyle{.areaAround = popupShadowArea, .paint = paintPopupShadow};
inline constexpr ShadowStyle kSurfaceShadowStyle{.areaAround = surfaceShadowArea, .paint = paintSurfaceShadow};

/// Paints a shadow that falls outside its caster, from a sibling right behind the caster.
class SiblingShadow final : public juce::Component, juce::ComponentListener
{
  public:
    using Shape = std::function<juce::Rectangle<std::int32_t>()>;

    /// Adds itself to the parent of \p caster. \p shape is in \p caster's coordinates and must lie inside it.
    /// Without \p shape, all of \p caster casts the shadow.
    SiblingShadow(Component& caster, ShadowStyle style, Shape shape = {});
    ~SiblingShadow() override;

    void paint(juce::Graphics& g) override;

  private:
    void componentMovedOrResized(Component& component, bool wasMoved, bool wasResized) override;
    void componentBroughtToFront(Component& component) override;
    void componentVisibilityChanged(Component& component) override;
    void componentParentHierarchyChanged(Component& component) override;

    void follow();

    Component& caster_;
    ShadowStyle style_;
    Shape shape_;
};

} // namespace guitarcomposer::plugin
