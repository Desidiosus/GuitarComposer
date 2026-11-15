// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

/// Option buttons with exactly one chosen. Subclasses own, lay out and paint the buttons.
template <typename Base> class SingleChoice : public Base
{
  protected:
    void addOption(juce::Button& option)
    {
        option.setRadioGroupId(kRadioGroup);
        option.setClickingTogglesState(true);
        option.onClick = [this, index = static_cast<std::int32_t>(options_.size())] { optionClicked(index); };
        options_.push_back(&option);
        this->addAndMakeVisible(option);
    }

    void setSelectedIndex(const std::int32_t index)
    {
        selected_ = index;
        for (std::size_t option = 0; option < options_.size(); ++option)
        {
            options_[option]->setToggleState(std::cmp_equal(option, index), juce::dontSendNotification);
        }
    }

    virtual void selectionChanged(std::int32_t index) = 0;

  private:
    static constexpr std::int32_t kRadioGroup = 1;

    void optionClicked(const std::int32_t index)
    {
        if (index != selected_)
        {
            selected_ = index;
            selectionChanged(index);
        }
    }

    std::vector<juce::Button*> options_;
    std::int32_t selected_ = 0;
};

} // namespace guitarcomposer::plugin
