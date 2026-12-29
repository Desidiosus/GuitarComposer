// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/ComponentLayout.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::plugin;

namespace
{

class ButtonRow final : public juce::Component
{
  public:
    explicit ButtonRow(const std::int32_t& preferredButtonWidth) : preferredButtonWidth_(preferredButtonWidth)
    {
        addAndMakeVisible(button_);
    }

    void resized() override { button_.setBounds(getLocalBounds().withWidth(preferredButtonWidth_)); }
    [[nodiscard]] std::int32_t buttonWidth() const { return button_.getWidth(); }

  private:
    const std::int32_t& preferredButtonWidth_;
    Component button_;
};

} // namespace

TEST_CASE("nested and hidden components are laid out again", "[layout]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    std::int32_t preferredButtonWidth = 20;
    juce::Component window;
    juce::Component view;
    ButtonRow visibleRow(preferredButtonWidth);
    ButtonRow hiddenRow(preferredButtonWidth);
    window.addAndMakeVisible(view);
    view.addAndMakeVisible(visibleRow);
    view.addChildComponent(hiddenRow);
    visibleRow.setSize(200, 30);
    hiddenRow.setSize(200, 30);

    preferredButtonWidth = 30;
    layOutWithChildren(window);

    CHECK(visibleRow.buttonWidth() == 30);
    CHECK(hiddenRow.buttonWidth() == 30);
}
