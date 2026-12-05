// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/ChordGroupMenu.h"

#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/FieldPopup.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

struct GroupText
{
    theory::ChordGroup group;
    const char* name;
    const char* examples;
};

constexpr std::array<GroupText, theory::kChordGroupCount> kGroupTexts{{
    {.group = theory::ChordGroup::MajorMinor, .name = "Major & minor", .examples = "C and Em"},
    {.group = theory::ChordGroup::Power, .name = "Power chords", .examples = "C5"},
    {.group = theory::ChordGroup::Suspended, .name = "Suspended", .examples = "Csus2 and Csus4"},
    {.group = theory::ChordGroup::SixthsAndAdded, .name = "Sixths & added notes", .examples = "C6, Cadd9 and Em6"},
    {.group = theory::ChordGroup::Sevenths, .name = "Sevenths", .examples = "C7, Cmaj7 and Em7"},
    {.group = theory::ChordGroup::Extended, .name = "Extended", .examples = "C9, Cmaj9, Em11 and C13"},
    {.group = theory::ChordGroup::DiminishedAugmented, .name = "Diminished & augmented", .examples = "Cdim and Caug"},
    {.group = theory::ChordGroup::Altered, .name = "Altered", .examples = "C7b9, C7#9 and Cmaj7#11"},
}};

juce::String summaryOf(const theory::ChordGroupSet groups)
{
    if (groups.empty())
    {
        return "All";
    }
    const auto chosen = kGroupTexts |
                        std::views::filter([&](const GroupText& text) { return groups.contains(text.group); }) |
                        std::ranges::to<std::vector>();
    return chosen.size() == 1 ? juce::String(chosen.front().name) : countText(chosen.size(), "type");
}

} // namespace

ChordGroupMenu::GroupList::GroupList(const theory::ChordGroupSet groups, const Component& field,
                                     std::function<void(theory::ChordGroupSet)> changed, std::function<void()> closed)
    : groups_(groups), rowHeight_(widthForFont(field, Metrics::kControlHeight)),
      buttonGap_(widthForFont(field, Metrics::kPopupButtonGap)), changed_(std::move(changed)),
      closed_(std::move(closed))
{
    // The list takes the focus when it opens, so no row shows a focus mark until Tab.
    setWantsKeyboardFocus(true);
    for (std::size_t index = 0; index < rows_.size(); ++index)
    {
        const auto& [group, name, examples] = kGroupTexts[index];
        auto& row = rows_[index];
        row.setButtonText(name);
        row.onClick = [this, group = group]
        { choose(groups_.contains(group) ? groups_.without(group) : groups_.with(group)); };
        row.setMouseClickGrabsKeyboardFocus(false);
        setHint(row, {.label = name, .text = juce::String("Chords like ") + examples + "."});
        addAndMakeVisible(row);
    }
    all_.onClick = [this] { choose({}); };
    all_.setMouseClickGrabsKeyboardFocus(false);
    setHint(all_, {.label = "All", .text = "Show every chord type."});
    addAndMakeVisible(all_);
    showGroups();

    const auto rowCount = static_cast<std::int32_t>(rows_.size()) + 1;
    setSize(FieldPopup::contentWidthFor(field), rowCount * rowHeight_ + buttonGap_);
}

ChordGroupMenu::GroupList::~GroupList()
{
    closed_();
}

void ChordGroupMenu::GroupList::choose(const theory::ChordGroupSet groups)
{
    groups_ = groups;
    showGroups();
    changed_(groups_);
}

void ChordGroupMenu::GroupList::showGroups()
{
    for (std::size_t index = 0; index < rows_.size(); ++index)
    {
        rows_[index].setToggleState(groups_.contains(kGroupTexts[index].group), juce::dontSendNotification);
    }
    if (groups_.empty() && all_.hasKeyboardFocus(false))
    {
        rows_.front().grabKeyboardFocus();
    }
    all_.setEnabled(!groups_.empty());
}

void ChordGroupMenu::GroupList::resized()
{
    auto area = getLocalBounds();
    for (auto& row : rows_)
    {
        row.setBounds(area.removeFromTop(rowHeight_));
    }
    area.removeFromTop(buttonGap_);
    all_.setBounds(area.removeFromTop(rowHeight_));
}

ChordGroupMenu::ChordGroupMenu()
{
    setGroups(groups_);
}

void ChordGroupMenu::setGroups(const theory::ChordGroupSet groups)
{
    groups_ = groups;
    setText(summaryOf(groups_), juce::dontSendNotification);
}

void ChordGroupMenu::showPopup()
{
    auto list = std::make_unique<GroupList>(
        groups_, *this,
        [menu = SafePointer(this)](const theory::ChordGroupSet groups)
        {
            if (menu == nullptr)
            {
                return;
            }
            menu->setGroups(groups);
            if (menu->onGroupsChanged)
            {
                menu->onGroupsChanged(groups);
            }
        },
        [menu = SafePointer(this)]
        {
            if (menu != nullptr)
            {
                menu->hidePopup();
            }
        });
    FieldPopup::open(std::move(list), *this, PopupEdge::Left);
}

} // namespace guitarcomposer::plugin
