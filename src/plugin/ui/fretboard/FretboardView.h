// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/TuningCatalogue.h"
#include "plugin/ui/components/CapoMenu.h"
#include "plugin/ui/components/FieldPopup.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/ValueMenu.h"
#include "plugin/ui/fretboard/FretboardBoard.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class FretboardView final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const guitar::Tuning&)> onTuningChange;
        std::function<void(std::int32_t)> onCapoChange;
        std::function<void(const FretClick&)> onNoteClick;
        std::function<void(const FretClick&)> onNoteEdit;
    };

    FretboardView(const guitar::TuningCatalogue& tunings, Callbacks callbacks);
    ~FretboardView() override;

    void setModel(const FretboardModel& model);
    void scrollIntoView(const guitar::Shape& shape);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    void setTuningItems(const guitar::TuningCatalogue& tunings);
    void setTuning(const guitar::Tuning& tuning);
    void openSettings();
    [[nodiscard]] juce::Rectangle<std::int32_t> sidePanelArea() const;
    [[nodiscard]] std::int32_t scrollBarThickness() const;
    [[nodiscard]] std::int32_t scrolledFromNut() const;
    void scrollFromNut(std::int32_t distance);

    bool leftHanded_ = false;
    std::int32_t viewWidth_ = -1;
    ValueMenu<guitar::Tuning> tuning_;
    CapoMenu capo_;
    IconButton settingsButton_;
    SafePointer<FieldPopup> settingsPopup_;
    FretboardBoard board_;
    juce::Viewport viewport_;
};

} // namespace guitarcomposer::plugin
