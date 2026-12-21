// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/TextLink.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class StepperField final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(std::int32_t step)> onStep;
        /// Leave empty for plain text.
        std::function<void()> onTextClick;
    };

    struct Hints
    {
        Hint text;
        Hint previous;
        Hint next;
    };

    StepperField(const juce::String& itemName, Callbacks callbacks, const Hints& hints);

    void setText(const juce::String& text);
    void setSteppingEnabled(bool enabled);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    [[nodiscard]] LinkLook textLook() const;

    std::function<void(std::int32_t step)> onStep_;
    juce::String text_;
    TextLink textLink_;
    IconButton previous_;
    IconButton next_;
};

} // namespace guitarcomposer::plugin
