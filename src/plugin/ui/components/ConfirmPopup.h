// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ModalPopup.h"
#include "plugin/ui/components/WordButton.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct Confirmation
{
    juce::String message;
    juce::String action;
};

class ConfirmPopup final : public ModalPopup
{
  public:
    ConfirmPopup();

    void show(const Component& anchor, Confirmation confirmation, std::function<void()> onConfirm);
    void close() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void parentSizeChanged() override;

  private:
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogArea() const override;
    bool dialogKeyPressed(const juce::KeyPress& key) override;
    void confirm();

    juce::String message_;
    std::function<void()> onConfirm_;
    WordButton action_{{}, WordButtonStyle::Raised};
    WordButton cancel_{"Cancel", WordButtonStyle::Outlined};
};

} // namespace guitarcomposer::plugin
