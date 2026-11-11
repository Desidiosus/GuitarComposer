// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"
#include "plugin/ui/components/ValueMenu.h"
#include "plugin/ui/sketch/ChordRow.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class ChordRowView final : public juce::Component
{
  public:
    ChordRowView(ChordRow::Callbacks callbacks, std::function<void(GridStep)> gridChosen);

    void setModel(ChordRowModel model);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    [[nodiscard]] std::int32_t toolbarHeight() const;
    [[nodiscard]] std::int32_t scrollBarThickness() const;

    juce::Label gridLabel_;
    ValueMenu<GridStep> grid_;
    ChordRow row_;
    juce::Viewport viewport_;
};

} // namespace guitarcomposer::plugin
