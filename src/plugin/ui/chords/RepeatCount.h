// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/FieldPopup.h"
#include "plugin/ui/components/NumberStepper.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class RepeatCount final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void()> onOpen;
        std::function<void(std::int32_t passCount)> onPassCountChange;
        std::function<void()> onClose;
    };

    explicit RepeatCount(Callbacks callbacks);
    ~RepeatCount() override;

    void setPassCount(std::int32_t passCount);
    /// \p endSign is in \p anchor's coordinates.
    void openPopup(juce::Component& anchor, juce::Rectangle<std::int32_t> endSign);
    void closePopup();
    /// A repeat that plays twice displays no count, as in sheet music. The open popup displays the count in its place.
    [[nodiscard]] bool isDisplayed() const;
    [[nodiscard]] std::int32_t preferredWidth() const;

    void paint(juce::Graphics& g) override;

  private:
    [[nodiscard]] juce::Font font() const;
    [[nodiscard]] juce::String countText() const;

    Callbacks callbacks_;
    std::int32_t passCount_ = 0;
    SafePointer<FieldPopup> popup_;
    SafePointer<NumberStepper> stepper_;
};

} // namespace guitarcomposer::plugin
