// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct LinkLook
{
    juce::Font font;
    juce::String text;
    juce::Colour colour;
    juce::Justification justification;
};

class TextLink final : public juce::Component
{
  public:
    /// Leave \p onClick empty for plain text.
    TextLink(std::function<LinkLook()> look, std::function<void()> onClick);

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;

  private:
    std::function<LinkLook()> look_;
    std::function<void()> onClick_;
};

float fittedTextWidth(const juce::Font& font, const juce::String& text, juce::Rectangle<float> area);

} // namespace guitarcomposer::plugin
