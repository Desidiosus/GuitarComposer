// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/PopupPlacement.h"
#include "plugin/ui/components/SiblingShadow.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace guitarcomposer::plugin
{

class FieldPopup final : public juce::Component
{
  public:
    /// The popup deletes itself and \p content once it closes.
    static void open(std::unique_ptr<Component> content, Component& field, PopupEdge edge);
    /// Content this wide makes the popup as wide as \p field.
    [[nodiscard]] static std::int32_t contentWidthFor(const Component& field);

    void close();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void parentSizeChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void inputAttemptWhenModal() override;

  private:
    FieldPopup(std::unique_ptr<Component> content, Component& field, PopupEdge edge);

    void place();
    void closeWithoutReopening();
    [[nodiscard]] bool isMouseOverField() const;

    std::unique_ptr<Component> content_;
    SafePointer<Component> field_;
    PopupEdge edge_;
    SiblingShadow shadow_{*this, kPopupShadowStyle};
};

} // namespace guitarcomposer::plugin
