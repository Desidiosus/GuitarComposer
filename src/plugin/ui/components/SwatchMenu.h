// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SettingControl.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

struct SwatchItem
{
    juce::String label;
    /// Returns the swatch colour for the component's current theme. Leave it empty for an item without a swatch.
    std::function<juce::Colour(const juce::Component&)> swatch;
    bool separatorAfter = false;
};

/// An item without a swatch is shown dimmed on the button.
class SwatchMenu : public SettingControl
{
  public:
    using Option = SwatchItem;

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;

  protected:
    explicit SwatchMenu(std::vector<Option> options);

    void setSelectedIndex(std::int32_t index);
    virtual void selectionChanged(std::int32_t index) = 0;

  private:
    class Face final : public juce::Button
    {
      public:
        explicit Face(SwatchMenu& menu);

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

      private:
        SwatchMenu& menu_;
    };

    void openMenu();
    void choose(std::size_t index);

    std::vector<Option> options_;
    std::size_t selected_ = 0;
    Face face_{*this};
};

} // namespace guitarcomposer::plugin
