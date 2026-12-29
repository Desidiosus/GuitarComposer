// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/FieldPopup.h"
#include "plugin/ui/components/IconButton.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace guitarcomposer::plugin
{

class SettingsButton final : public IconButton
{
  public:
    SettingsButton(const juce::String& label, const juce::String& hintText);
    ~SettingsButton() override;

    void openPopup(std::unique_ptr<Component> content, Component& anchor, PopupEdge edge, std::int32_t gap);

  private:
    SafePointer<FieldPopup> popup_;
};

} // namespace guitarcomposer::plugin
