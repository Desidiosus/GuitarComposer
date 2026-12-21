// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <ranges>
#include <span>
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
        juce::String group = {};
    };

    ValueMenu()
    {
        onChange = [this] { chooseItem(getSelectedId()); };
    }

    std::function<void(const Value&)> onChoose;

    /// Neighbouring entries with the same Entry::group share a submenu.
    void setItems(std::vector<Entry> entries)
    {
        clear(juce::dontSendNotification);
        values_.clear();
        for (auto&& groupEntries : entries | std::views::chunk_by([](const Entry& first, const Entry& second)
                                                                  { return first.group == second.group; }))
        {
            const auto& group = groupEntries.front().group;
            if (group.isEmpty())
            {
                addEntries(groupEntries, *getRootMenu());
                continue;
            }
            juce::PopupMenu submenu;
            addEntries(groupEntries, submenu);
            getRootMenu()->addSubMenu(group, submenu);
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

    [[nodiscard]] std::optional<Value> selectedValue() const { return valueOf(getSelectedId()); }

    void showPopup() override
    {
        focusBeforeMenu_ = hasKeyboardFocus(false) ? nullptr : getCurrentlyFocusedComponent();
        ComboBox::showPopup();
    }

    void focusGained(const FocusChangeType cause) override
    {
        const auto previousFocus = std::exchange(focusBeforeMenu_, nullptr);
        if (cause == focusChangedDirectly && previousFocus != nullptr)
        {
            previousFocus->grabKeyboardFocus();
            return;
        }
        ComboBox::focusGained(cause);
    }

  protected:
    void chooseItem(const std::int32_t id) const
    {
        if (const auto value = valueOf(id); value && onChoose)
        {
            onChoose(*value);
        }
    }

  private:
    static constexpr std::int32_t kFirstItemId = 1;

    [[nodiscard]] std::optional<Value> valueOf(const std::int32_t id) const
    {
        const auto index = id - kFirstItemId;
        if (index < 0 || std::cmp_greater_equal(index, values_.size()))
        {
            return std::nullopt;
        }
        return values_[static_cast<std::size_t>(index)];
    }

    void addEntries(std::span<Entry> entries, juce::PopupMenu& menu)
    {
        for (auto& entry : entries)
        {
            menu.addItem(static_cast<std::int32_t>(values_.size()) + kFirstItemId, entry.label);
            values_.push_back(std::move(entry.value));
        }
    }

    std::vector<Value> values_;
    SafePointer<Component> focusBeforeMenu_;
};

} // namespace guitarcomposer::plugin
