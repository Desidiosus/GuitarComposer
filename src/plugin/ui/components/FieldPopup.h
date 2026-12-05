// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Metrics.h"
#include "plugin/ui/components/PopupPlacement.h"
#include "plugin/ui/components/SiblingShadow.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace guitarcomposer::plugin
{

class FieldPopup final : public juce::Component
{
  public:
    /// The popup deletes itself and \p content once it closes.
    static FieldPopup& open(std::unique_ptr<Component> content, Component& field, PopupEdge edge,
                            std::int32_t gap = Metrics::kFieldPopupGap, std::function<void()> onClose = {});
    /// Content this wide makes the popup as wide as \p field.
    [[nodiscard]] static std::int32_t contentWidthFor(const Component& field);

    void close();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void parentSizeChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void inputAttemptWhenModal() override;

  private:
    FieldPopup(std::unique_ptr<Component> content, Component& field, PopupEdge edge, std::int32_t gap,
               std::function<void()> onClose);

    void place();
    void closeWithoutReopening();
    [[nodiscard]] bool isMouseOverField() const;

    std::unique_ptr<Component> content_;
    SafePointer<Component> field_;
    SafePointer<Component> focusBeforeOpening_;
    PopupEdge edge_;
    std::int32_t gap_;
    std::function<void()> onClose_;
    SiblingShadow shadow_{*this, kPopupShadowStyle};
};

} // namespace guitarcomposer::plugin
