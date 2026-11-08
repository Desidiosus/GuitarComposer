// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/TuningCatalogue.h"
#include "plugin/ui/components/CapoMenu.h"
#include "plugin/ui/fretboard/FretboardBoard.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

class FretboardView final : public juce::Component
{
  public:
    explicit FretboardView(const guitar::TuningCatalogue& tunings);

    void setModel(const FretboardModel& model);
    [[nodiscard]] std::int32_t preferredHeight() const;

    std::function<void(const guitar::Tuning&)> onTuningChosen;
    std::function<void(std::int32_t)> onCapoChosen;
    std::function<void(const FretClick&)> onNoteClicked;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    void fillTunings(const guitar::TuningCatalogue& tunings);
    void showTuning(const guitar::Tuning& tuning);
    [[nodiscard]] std::int32_t headerHeight() const;
    [[nodiscard]] std::int32_t scrollBarThickness() const;
    [[nodiscard]] std::int32_t scrolledFromNut() const;
    void scrollFromNut(std::int32_t distance);

    std::vector<guitar::Tuning> listed_;
    bool leftHanded_ = false;
    std::int32_t viewWidth_ = -1;
    juce::ComboBox tuning_;
    CapoMenu capo_;
    FretboardBoard board_;
    juce::Viewport viewport_;
};

} // namespace guitarcomposer::plugin
