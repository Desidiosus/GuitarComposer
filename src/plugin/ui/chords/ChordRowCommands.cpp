// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"
#include "plugin/Utf8Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordRow.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kEditChordItem = "Edit chord";
constexpr auto kTypeChordItem = "Type chord";
constexpr auto kRepeatItem = "Repeat";
constexpr auto kRemoveRepeatItem = "Remove repeat";
constexpr auto kEndingsItem = "Alternate endings";
constexpr auto kRemoveEndingsItem = "Remove endings";
constexpr auto kCutItem = "Cut";
constexpr auto kCopyItem = "Copy";
constexpr auto kPasteItem = "Paste";
constexpr auto kDeleteItem = "Delete";
constexpr auto kDoubleLengthItem = "Double length";
constexpr auto kHalveLengthItem = "Halve length";
constexpr auto kCopyChordNamesItem = "Copy chord names";
constexpr auto kEnterShortcut = "Enter";
constexpr auto kCutShortcut = "Ctrl+X";
constexpr auto kCopyShortcut = "Ctrl+C";
constexpr auto kPasteShortcut = "Ctrl+V";
constexpr auto kDeleteShortcut = "Del";
constexpr double kDoubleFactor = 2.0;
constexpr double kHalveFactor = 0.5;

bool isLetterShortcut(const juce::KeyPress& key, const char letter)
{
    return key == juce::KeyPress(letter, juce::ModifierKeys::commandModifier, 0);
}

struct CommandText
{
    const char* label;
    const char* shortcut = "";
};

CommandText commandText(const ChordRowCommand command)
{
    switch (command)
    {
    case ChordRowCommand::TypeChord:
        return {.label = kTypeChordItem, .shortcut = kEnterShortcut};
    case ChordRowCommand::Repeat:
        return {.label = kRepeatItem};
    case ChordRowCommand::Endings:
        return {.label = kEndingsItem};
    case ChordRowCommand::Cut:
        return {.label = kCutItem, .shortcut = kCutShortcut};
    case ChordRowCommand::Copy:
        return {.label = kCopyItem, .shortcut = kCopyShortcut};
    case ChordRowCommand::Paste:
        return {.label = kPasteItem, .shortcut = kPasteShortcut};
    case ChordRowCommand::Delete:
        return {.label = kDeleteItem, .shortcut = kDeleteShortcut};
    case ChordRowCommand::DoubleLength:
        return {.label = kDoubleLengthItem};
    case ChordRowCommand::HalveLength:
        return {.label = kHalveLengthItem};
    case ChordRowCommand::CopyChordNames:
        return {.label = kCopyChordNamesItem};
    case ChordRowCommand::EditChord:
        return {.label = kEditChordItem};
    }
    return {.label = ""};
}

std::optional<ChordRowCommand> keyCommand(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey)
    {
        return ChordRowCommand::TypeChord;
    }
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        return ChordRowCommand::Delete;
    }
    if (isLetterShortcut(key, 'x'))
    {
        return ChordRowCommand::Cut;
    }
    if (isLetterShortcut(key, 'c'))
    {
        return ChordRowCommand::Copy;
    }
    if (isLetterShortcut(key, 'v'))
    {
        return ChordRowCommand::Paste;
    }
    return std::nullopt;
}

} // namespace

void ChordRow::showBlockMenu()
{
    auto menu = themedMenu(*this);
    std::vector firstGroup{ChordRowCommand::EditChord, ChordRowCommand::TypeChord, ChordRowCommand::Repeat};
    if (model_.section.repeat)
    {
        firstGroup.push_back(ChordRowCommand::Endings);
    }
    addCommandGroup(menu, firstGroup);
    addCommandGroup(
        menu, std::array{ChordRowCommand::Cut, ChordRowCommand::Copy, ChordRowCommand::Paste, ChordRowCommand::Delete});
    addCommandGroup(menu, std::array{ChordRowCommand::DoubleLength, ChordRowCommand::HalveLength});
    addCommandGroup(menu, std::array{ChordRowCommand::CopyChordNames});
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(),
                       [safe = SafePointer(this)](const std::int32_t chosen)
                       {
                           if (safe != nullptr && chosen != 0)
                           {
                               safe->runIfAllowed(static_cast<ChordRowCommand>(chosen));
                           }
                       });
}

void ChordRow::addCommandGroup(juce::PopupMenu& menu, const std::span<const ChordRowCommand> commands) const
{
    if (menu.getNumItems() > 0)
    {
        menu.addSeparator();
    }
    for (const auto command : commands)
    {
        juce::PopupMenu::Item item(commandLabel(command));
        item.itemID = std::to_underlying(command);
        item.shortcutKeyDescription = commandText(command).shortcut;
        item.isEnabled = canRun(command);
        menu.addItem(item);
    }
}

const char* ChordRow::commandLabel(const ChordRowCommand command) const
{
    if (command == ChordRowCommand::Repeat)
    {
        return model_.section.repeat ? kRemoveRepeatItem : kRepeatItem;
    }
    if (command == ChordRowCommand::Endings && session::hasEndings(model_.section))
    {
        return kRemoveEndingsItem;
    }
    return commandText(command).label;
}

bool ChordRow::canRun(const ChordRowCommand command) const
{
    switch (command)
    {
    case ChordRowCommand::TypeChord:
        return selection_.single().has_value();
    case ChordRowCommand::EditChord:
        return selection_.single() && hasChordAt(*selection_.single());
    case ChordRowCommand::Repeat:
        return callbacks_.isRepeatEnabled();
    case ChordRowCommand::Endings:
        return canChangeEndings();
    case ChordRowCommand::Paste:
        return !copied_.empty();
    case ChordRowCommand::DoubleLength:
        return canChangeSelectedLengths(LengthChange::Double);
    case ChordRowCommand::HalveLength:
        return canChangeSelectedLengths(LengthChange::Halve);
    case ChordRowCommand::Cut:
    case ChordRowCommand::Copy:
    case ChordRowCommand::Delete:
    case ChordRowCommand::CopyChordNames:
        return !selection_.empty();
    }
    return false;
}

bool ChordRow::canChangeEndings() const
{
    const auto& section = model_.section;
    if (playing_ || !section.repeat || selection_.empty())
    {
        return false;
    }
    return section.repeat->hasEndings() ||
           progression::canAddEndings(section, selection_.indices().front(), model_.songMeter);
}

bool ChordRow::runIfAllowed(const ChordRowCommand command)
{
    if (!canRun(command))
    {
        return false;
    }
    run(command);
    return true;
}

void ChordRow::run(const ChordRowCommand command)
{
    switch (command)
    {
    case ChordRowCommand::TypeChord:
        typeSelected();
        return;
    case ChordRowCommand::Repeat:
        callbacks_.onRepeatClick();
        return;
    case ChordRowCommand::Endings:
        callbacks_.onEndingsClick(selection_.indices().front());
        return;
    case ChordRowCommand::Cut:
        cutSelected();
        return;
    case ChordRowCommand::Copy:
        copySelected();
        return;
    case ChordRowCommand::Paste:
        pasteCopied();
        return;
    case ChordRowCommand::Delete:
        deleteSelected();
        return;
    case ChordRowCommand::DoubleLength:
        changeSelectedLengths(LengthChange::Double);
        return;
    case ChordRowCommand::HalveLength:
        changeSelectedLengths(LengthChange::Halve);
        return;
    case ChordRowCommand::CopyChordNames:
        copySelectedNames();
        return;
    case ChordRowCommand::EditChord:
        callbacks_.onEditChordRequest(*selection_.single());
        return;
    }
}

void ChordRow::typeSelected()
{
    if (const auto single = selection_.single())
    {
        openField(*single);
    }
}

void ChordRow::copySelected()
{
    copied_ = progression::slotsAt(model_.section, selection_.indices());
}

void ChordRow::cutSelected()
{
    copySelected();
    callbacks_.onCut(selection_.indices());
}

void ChordRow::pasteCopied()
{
    const auto indices = selection_.indices();
    const auto lastSelected = indices.empty() ? std::nullopt : std::optional(indices.back());
    if (const auto pasted = callbacks_.onPaste(lastSelected, copied_))
    {
        scrollAddedIntoView(*pasted);
    }
}

void ChordRow::deleteSelected()
{
    const auto indices = selection_.indices();
    callbacks_.onDelete(indices);
    const auto first = indices.front();
    select(first < model_.section.slots.size() ? std::optional(first) : std::nullopt);
}

progression::MultiplySlotLengths ChordRow::lengthChangeEdit(const LengthChange change) const
{
    return {.indices = selection_.indices(),
            .factor = change == LengthChange::Halve ? kHalveFactor : kDoubleFactor,
            .minSlotBeats = gridStepBeats()};
}

bool ChordRow::canChangeSelectedLengths(const LengthChange change) const
{
    return progression::applyEdit(model_.section, lengthChangeEdit(change), model_.songMeter).outcome ==
           progression::EditOutcome::Changed;
}

void ChordRow::changeSelectedLengths(const LengthChange change)
{
    callbacks_.onLengthsChange(change, lengthChangeEdit(change));
}

void ChordRow::copySelectedNames() const
{
    juce::SystemClipboard::copyTextToClipboard(textOf(chordNamesText(model_.slotTexts, selection_.indices())));
}

bool ChordRow::runCommandKey(const juce::KeyPress& key)
{
    if (isLetterShortcut(key, 'a') && !editingChord_)
    {
        changeSelection([count = model_.section.slots.size()](ChordSelection& selection)
                        { selection.selectAll(count); });
        return true;
    }
    const auto command = keyCommand(key);
    if (!command || field_.index())
    {
        return false;
    }
    return runIfAllowed(*command);
}

} // namespace guitarcomposer::plugin
