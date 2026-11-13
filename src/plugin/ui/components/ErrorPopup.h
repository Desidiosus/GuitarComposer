// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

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

    /// Stays next to \p anchor while it or any of its parents move, and hides while
    /// \p anchor is scrolled out of sight.
    void show(Component& anchor, const juce::String& message);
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

    void place();

    juce::String message_;
    SafePointer<Component> anchor_;
    std::unique_ptr<AnchorWatcher> watcher_;
};

} // namespace guitarcomposer::plugin
