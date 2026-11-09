// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

template <typename Value> class ValueMenu : public juce::ComboBox
{
  public:
    struct Entry
    {
        Value value;
        juce::String label;
        juce::String heading = {};
    };

    ValueMenu()
    {
        onChange = [this] { chooseItem(getSelectedId()); };
    }

    std::function<void(const Value&)> onChoose;

    void setItems(std::vector<Entry> entries)
    {
        clear(juce::dontSendNotification);
        values_.clear();
        for (auto& entry : entries)
        {
            if (entry.heading.isNotEmpty())
            {
                addSectionHeading(entry.heading);
            }
            addItem(entry.label, static_cast<std::int32_t>(values_.size()) + kFirstItemId);
            values_.push_back(std::move(entry.value));
        }
    }

    bool setValue(const Value& value)
    {
        const auto found = std::ranges::find(values_, value);
        const bool listed = found != values_.end();
        setSelectedId(listed ? static_cast<std::int32_t>(found - values_.begin()) + kFirstItemId : 0,
                      juce::dontSendNotification);
        return listed;
    }

  protected:
    void chooseItem(const std::int32_t id) const
    {
        if (const auto index = id - kFirstItemId; index >= 0 && std::cmp_less(index, values_.size()) && onChoose)
        {
            onChoose(values_[static_cast<std::size_t>(index)]);
        }
    }

  private:
    static constexpr std::int32_t kFirstItemId = 1;

    std::vector<Value> values_;
};

} // namespace guitarcomposer::plugin
