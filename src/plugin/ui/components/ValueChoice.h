// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SegmentedChoice.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

template <typename Value, typename Choice = SegmentedChoice> class ValueChoice final : public Choice
{
  public:
    using Option = Choice::Option;

    struct Entry
    {
        Value value;
        Option option;
    };

    explicit ValueChoice(const std::vector<Entry>& entries)
        : Choice(entries | std::views::transform(&Entry::option) | std::ranges::to<std::vector>()),
          values_(entries | std::views::transform(&Entry::value) | std::ranges::to<std::vector>())
    {
    }

    std::function<void(Value)> onChange;

    void setSelected(const Value value)
    {
        this->setSelectedIndex(static_cast<std::int32_t>(std::ranges::find(values_, value) - values_.begin()));
    }

  protected:
    void selectionChanged(const std::int32_t index) override
    {
        if (onChange)
        {
            onChange(values_.at(static_cast<std::size_t>(index)));
        }
    }

  private:
    std::vector<Value> values_;
};

} // namespace guitarcomposer::plugin
