// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/shapes/Shape.h"
#include "plugin/ui/components/ModalPopup.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/WordButton.h"
#include "plugin/ui/library/CardGridView.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

class ShapesPopup final : public ModalPopup
{
  public:
    struct Model
    {
        juce::String title;
        std::vector<guitar::LibraryCard> cards;
        CardMarks marks;
        bool knownShapesOnly = false;
        bool mirrored = false;
    };

    struct Callbacks
    {
        std::function<void(const guitar::Shape& shape)> onPick;
        std::function<void(const guitar::LibraryCard& card)> onToggleKnown;
        std::function<void(bool knownShapesOnly)> onKnownShapesOnlyChange;
    };

    ShapesPopup(Callbacks callbacks, const juce::String& hintLabel);

    void open(const Component& anchor);
    void close() override;
    void setModel(Model model);

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    [[nodiscard]] juce::Rectangle<std::int32_t> dialogArea() const override;
    [[nodiscard]] juce::Rectangle<std::int32_t> headerArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> knownShapesOnlySwitchArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> footerArea() const;
    void scrollToRingedCard();

    juce::String title_;
    bool knownShapesOnly_ = false;
    Switch knownShapesOnlySwitch_;
    juce::Viewport viewport_;
    CardGridView grid_;
    WordButton done_;
    SafePointer<Component> focusBeforeOpening_;
};

} // namespace guitarcomposer::plugin
