// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class WordButtonStyle : std::uint8_t
{
    Raised,
    Outlined
};

struct WordButtonState
{
    bool enabled = true;
    bool highlighted = false;
    bool pressed = false;
    bool popupOpen = false;
    bool focused = false;
};

WordButtonState wordButtonStateOf(const juce::Button& button, bool isMouseOver, bool isButtonDown);

std::int32_t wordButtonWidth(const juce::Component& button, WordButtonStyle style, const juce::String& text,
                             bool hasIcon = false);
void paintWordButton(juce::Graphics& g, const juce::Component& button, WordButtonStyle style, const juce::String& text,
                     const juce::Path& icon, const WordButtonState& state);

/// The toggle state marks an open popup.
class WordButton final : public juce::Button
{
  public:
    WordButton(const juce::String& label, WordButtonStyle style, juce::Path icon = {});

    [[nodiscard]] std::int32_t preferredWidth() const;

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    WordButtonStyle style_;
    juce::Path icon_;
};

} // namespace guitarcomposer::plugin
