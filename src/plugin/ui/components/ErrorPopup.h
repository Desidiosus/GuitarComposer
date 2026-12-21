// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/PopupPlacement.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace guitarcomposer::plugin
{

class ErrorPopup final : public juce::Component
{
  public:
    ErrorPopup();
    ~ErrorPopup() override;

    void show(Component& field, const juce::String& message, PopupEdge edge = PopupEdge::Left);
    void showWithoutArrow(Component& anchor, const juce::String& message);
    void dismiss();

    void paint(juce::Graphics& g) override;

  private:
    class AnchorWatcher final : public juce::ComponentMovementWatcher
    {
      public:
        AnchorWatcher(Component& anchor, std::function<void()> changed);

        using ComponentMovementWatcher::componentMovedOrResized;
        using ComponentMovementWatcher::componentVisibilityChanged;
        void componentMovedOrResized(bool wasMoved, bool wasResized) override;
        void componentPeerChanged() override;
        void componentVisibilityChanged() override;

      private:
        std::function<void()> changed_;
    };

    void open(Component& anchor, const juce::String& message);
    void place();
    [[nodiscard]] juce::Path outlinePath() const;

    juce::String message_;
    SafePointer<Component> anchor_;
    std::unique_ptr<AnchorWatcher> watcher_;
    bool hasArrow_ = true;
    PopupEdge edge_ = PopupEdge::Left;
    juce::Rectangle<std::int32_t> body_;
    PopupArrow arrow_;
};

} // namespace guitarcomposer::plugin
