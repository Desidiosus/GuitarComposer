// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SiblingShadow.h"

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
    SiblingShadow shadow_{*this, kPopupShadowStyle};
};

} // namespace guitarcomposer::plugin
