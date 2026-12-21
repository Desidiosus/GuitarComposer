// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ButtonState.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class WordButtonStyle : std::uint8_t
{
    Raised,
    Outlined
};

struct Palette;

juce::Colour wordButtonFill(const Palette& palette, WordButtonStyle style, bool isActive, bool hovered);
std::int32_t wordButtonWidth(const juce::Component& button, WordButtonStyle style, const juce::String& text,
                             bool hasIcon = false);
void paintWordButton(juce::Graphics& g, const juce::Component& button, WordButtonStyle style, const juce::String& text,
                     const juce::Path& icon, const ButtonState& state);

/// The toggle state makes it look held down, as for an open popup.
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
