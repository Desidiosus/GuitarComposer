// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ModalPopup.h"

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
    void focusOfChildComponentChanged(FocusChangeType cause) override;
    void resized() override;
    void parentSizeChanged() override;

  private:
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogArea() const override;
    bool dialogKeyPressed(const juce::KeyPress& key) override;
    void confirm();
    void paintFocusRing(juce::Graphics& g) const;

    juce::String message_;
    std::function<void()> onConfirm_;
    juce::TextButton action_;
    juce::TextButton cancel_{"Cancel"};
};

} // namespace guitarcomposer::plugin
