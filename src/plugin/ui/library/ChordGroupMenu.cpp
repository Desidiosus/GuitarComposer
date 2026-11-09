// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/ChordGroupMenu.h"

#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <juce_audio_processors/juce_audio_processors.h>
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

constexpr std::array<GroupText, theory::kChordGroups.size()> kGroupTexts{{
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
    if (groups == theory::ChordGroupSet::all())
    {
        return "All";
    }
    const auto chosen = kGroupTexts |
                        std::views::filter([&](const GroupText& text) { return groups.contains(text.group); }) |
                        std::ranges::to<std::vector>();
    if (chosen.empty())
    {
        return "None";
    }
    return chosen.size() == 1 ? juce::String(chosen.front().name) : countText(chosen.size(), "type");
}

std::int32_t widestName(const juce::Font& font)
{
    return std::ranges::max(kGroupTexts |
                            std::views::transform([&](const GroupText& text) { return textWidth(font, text.name); }));
}

} // namespace

ChordGroupMenu::GroupList::GroupList(const theory::ChordGroupSet groups, const juce::Font& font,
                                     std::function<void(theory::ChordGroupSet)> changed, std::function<void()> closed)
    : groups_(groups), nameWidth_(widestName(font)), changed_(std::move(changed)), closed_(std::move(closed))
{
    for (std::size_t index = 0; index < switches_.size(); ++index)
    {
        const auto& [group, name, examples] = kGroupTexts[index];
        auto& toggle = switches_[index];
        toggle.setValue(groups_.contains(group));
        toggle.onChange = [this, group = group](const bool on)
        { choose(on ? groups_.with(group) : groups_.without(group)); };
        setHint(toggle, {.label = name, .text = juce::String("Chords like ") + examples + "."});
        addAndMakeVisible(toggle);
    }
    all_.onClick = [this] { choose(theory::ChordGroupSet::all()); };
    setHint(all_, {.label = "All", .text = "Show every chord type."});
    addAndMakeVisible(all_);
    none_.onClick = [this] { choose({}); };
    setHint(none_, {.label = "None", .text = "Turn every chord type off, then pick the ones you want."});
    addAndMakeVisible(none_);

    const auto rows = static_cast<std::int32_t>(switches_.size()) + 1;
    setSize(nameWidth_ + Metrics::kGutter + Metrics::kSwitchWidth + 2 * Metrics::kGap,
            rows * Metrics::kControlHeight + (rows + 1) * Metrics::kGap);
}

ChordGroupMenu::GroupList::~GroupList()
{
    closed_();
}

void ChordGroupMenu::GroupList::choose(const theory::ChordGroupSet groups)
{
    groups_ = groups;
    for (std::size_t index = 0; index < switches_.size(); ++index)
    {
        switches_[index].setValue(groups_.contains(kGroupTexts[index].group));
    }
    changed_(groups_);
}

void ChordGroupMenu::GroupList::paint(juce::Graphics& g)
{
    g.setColour(paletteOf(*this).text);
    g.setFont(textFont(*this));
    for (std::size_t index = 0; index < switches_.size(); ++index)
    {
        const auto row = switches_[index].getBounds().withX(Metrics::kGap).withWidth(nameWidth_);
        g.drawText(kGroupTexts[index].name, row, juce::Justification::centredLeft);
    }
}

void ChordGroupMenu::GroupList::resized()
{
    auto area = getLocalBounds().reduced(Metrics::kGap);
    for (auto& toggle : switches_)
    {
        auto row = area.removeFromTop(Metrics::kControlHeight);
        area.removeFromTop(Metrics::kGap);
        toggle.setBounds(row.removeFromRight(Metrics::kSwitchWidth)
                             .withSizeKeepingCentre(Metrics::kSwitchWidth, Metrics::kSwitchHeight));
    }
    auto buttons = area.removeFromTop(Metrics::kControlHeight);
    const auto buttonWidth = (buttons.getWidth() - Metrics::kGap) / 2;
    all_.setBounds(buttons.removeFromLeft(buttonWidth));
    none_.setBounds(buttons.removeFromRight(buttonWidth));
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
        groups_, textFont(*this),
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
    auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
    auto* window = editor != nullptr ? static_cast<Component*>(editor) : getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously(std::move(list), window->getLocalArea(this, getLocalBounds()), window);
}

} // namespace guitarcomposer::plugin
