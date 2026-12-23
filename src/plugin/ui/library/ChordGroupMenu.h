// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/chords/ChordGroups.h"
#include "plugin/ui/components/CheckRow.h"
#include "plugin/ui/components/WordButton.h"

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

    std::function<void(theory::ChordGroupSet)> onGroupsChange;

    void showPopup() override;

  private:
    class GroupList final : public Component
    {
      public:
        GroupList(theory::ChordGroupSet groups, const Component& field,
                  std::function<void(theory::ChordGroupSet)> onChange, std::function<void()> onClose);
        ~GroupList() override;

        void resized() override;

      private:
        void choose(theory::ChordGroupSet groups);
        void showGroups();

        theory::ChordGroupSet groups_;
        std::int32_t rowHeight_ = 0;
        std::int32_t buttonGap_ = 0;
        std::function<void(theory::ChordGroupSet)> onChange_;
        std::function<void()> onClose_;
        std::array<CheckRow, theory::kChordGroupCount> rows_;
        WordButton all_{"All", WordButtonStyle::Raised};
    };

    void setGroups(theory::ChordGroupSet groups);

    theory::ChordGroupSet groups_;
};

} // namespace guitarcomposer::plugin
