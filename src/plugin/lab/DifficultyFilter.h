// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

const char* difficultyLabel(guitar::Difficulty level);

class DifficultyFilter final : public juce::TextButton
{
  public:
    DifficultyFilter();

    [[nodiscard]] guitar::DifficultySet difficulties() const { return chosen_; }
    void setDifficulties(guitar::DifficultySet difficulties);

    std::function<void()> onChange;

  private:
    void showChoices();
    void choose(guitar::DifficultySet difficulties);

    guitar::DifficultySet chosen_ = guitar::DifficultySet::all();
};

} // namespace guitarcomposer::plugin
