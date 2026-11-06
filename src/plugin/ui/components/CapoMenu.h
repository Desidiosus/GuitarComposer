// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class CapoMenu final : public juce::ComboBox
{
  public:
    CapoMenu();

    void show(std::int32_t capo, std::int32_t highestCapo);

    std::function<void(std::int32_t)> onCapoChosen;

  private:
    void fill(std::int32_t highestCapo);
};

} // namespace guitarcomposer::plugin
