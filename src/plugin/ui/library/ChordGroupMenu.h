// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/chords/ChordGroups.h"
#include "plugin/ui/components/Switch.h"

#include <array>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class ChordGroupMenu final : public juce::ComboBox
{
  public:
    ChordGroupMenu();

    std::function<void(theory::ChordGroupSet)> onGroupsChanged;

    void showPopup() override;

  private:
    class GroupList final : public Component
    {
      public:
        GroupList(theory::ChordGroupSet groups, const juce::Font& font,
                  std::function<void(theory::ChordGroupSet)> changed, std::function<void()> closed);
        ~GroupList() override;

        void paint(juce::Graphics& g) override;
        void resized() override;

      private:
        void choose(theory::ChordGroupSet groups);

        theory::ChordGroupSet groups_;
        std::int32_t nameWidth_ = 0;
        std::function<void(theory::ChordGroupSet)> changed_;
        std::function<void()> closed_;
        std::array<Switch, theory::kChordGroups.size()> switches_;
        juce::TextButton all_{"All"};
        juce::TextButton none_{"None"};
    };

    void setGroups(theory::ChordGroupSet groups);

    theory::ChordGroupSet groups_ = theory::ChordGroupSet::all();
};

} // namespace guitarcomposer::plugin
