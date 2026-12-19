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
    /// The caller owns it. The popup holds it until it closes.
    juce::Component* choice = nullptr;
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
    struct Layout
    {
        juce::Rectangle<std::int32_t> box;
        juce::Rectangle<std::int32_t> message;
        juce::Rectangle<std::int32_t> choice;
        juce::Rectangle<std::int32_t> buttons;
    };

    [[nodiscard]] Layout layout() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogArea() const override;
    bool dialogKeyPressed(const juce::KeyPress& key) override;
    void confirm();
    void setChoice(juce::Component* choice);

    juce::String message_;
    juce::Component* choice_ = nullptr;
    std::function<void()> onConfirm_;
    WordButton action_{{}, WordButtonStyle::Raised};
    WordButton cancel_{"Cancel", WordButtonStyle::Outlined};
};

} // namespace guitarcomposer::plugin
