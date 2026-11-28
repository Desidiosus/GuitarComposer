// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct Confirmation
{
    juce::String message;
    juce::String action;
};

class ConfirmPopup final : public juce::Component
{
  public:
    ConfirmPopup();

    void show(const Component& anchor, Confirmation confirmation, std::function<void()> onConfirm);
    void dismiss();

    void paint(juce::Graphics& g) override;
    void focusOfChildComponentChanged(FocusChangeType cause) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void parentSizeChanged() override;

  private:
    [[nodiscard]] juce::Rectangle<std::int32_t> boxArea() const;
    void confirm();
    void paintFocusRing(juce::Graphics& g) const;

    juce::String message_;
    std::function<void()> onConfirm_;
    juce::TextButton action_;
    juce::TextButton cancel_{"Cancel"};
};

} // namespace guitarcomposer::plugin
