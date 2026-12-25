// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/RepeatHint.h"

#include "engine/progression/Repeat.h"
#include "engine/text/Join.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <optional>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kRepeatWhilePlayingHint = "Stop playback to change the repeat.";
constexpr auto kNothingToRepeatHint = "Add chords to repeat them.";
constexpr auto kRemoveRepeatHint = "Removes the repeat. The chords stay.";
constexpr auto kRepeatHint = "Repeats the selected chords. Shift+click a chord to select the chords up to it.";
constexpr auto kRepeatSectionHint = "Repeats the whole section. Select chords to repeat only those.";
constexpr auto kWholeBarsHint = "A repeat holds whole bars";
constexpr auto kRestName = "the rest";
constexpr auto kDragSignHint = "Drag it to change which bars repeat.";
constexpr auto kHeldEndSignRemovesEndingsHint =
    "Let go here to remove the endings. Their chords then play once after the repeat.";

std::string barsText(const session::Section& section, const theory::Meter& meter, const progression::SlotRange bars)
{
    const double endBeats = section.startBeatsOf(bars.end());
    const std::int32_t first = theory::barStartAt(meter, section.startBeatsOf(bars.first)).bar;
    const std::int32_t last = theory::barStartAt(meter, endBeats).bar - (theory::isOnBarLine(meter, endBeats) ? 1 : 0);
    return first == last ? std::format("Repeats bar {}.", first) : std::format("Repeats bars {}–{}.", first, last);
}

std::optional<std::string> chordNameAt(const session::Section& section, std::span<const SlotText> slotTexts,
                                       const std::size_t slot)
{
    if (progression::isRestAt(section, slot) || slot >= slotTexts.size())
    {
        return std::nullopt;
    }
    return slotTexts[slot].label;
}

std::vector<std::string> unselectedChordNames(const session::Section& section, const progression::SlotRange bars,
                                              const progression::SlotRange selection,
                                              std::span<const SlotText> slotTexts)
{
    std::vector<std::string> names;
    for (std::size_t slot = bars.first; slot < bars.end(); ++slot)
    {
        if (const auto name = chordNameAt(section, slotTexts, slot); name && !selection.contains(slot))
        {
            names.push_back(*name);
        }
    }
    return names;
}

std::string unselectedChordsText(const std::vector<std::string>& unselectedNames)
{
    return std::format("{} {} too.", text::listed(unselectedNames), unselectedNames.size() == 1 ? "comes" : "come");
}

std::string wholeBarsText(const std::vector<std::string>& unselectedNames)
{
    return unselectedNames.empty() ? std::format("{}.", kWholeBarsHint)
                                   : std::format("{}, so {}", kWholeBarsHint, unselectedChordsText(unselectedNames));
}

std::string addHint(const session::Section& section, const theory::Meter& songMeter,
                    const std::span<const std::size_t> selected, const std::span<const SlotText> slotTexts)
{
    if (selected.empty())
    {
        return kRepeatSectionHint;
    }
    const auto selection = progression::selectionRange(section, selected);
    const auto bars = progression::wholeBarsAround(section, songMeter, selection);
    if (bars == selection)
    {
        return kRepeatHint;
    }
    const auto meter = session::sectionMeter(section, songMeter);
    const auto unselectedNames = unselectedChordNames(section, bars, selection, slotTexts);
    const auto repeatedBarsText = barsText(section, meter, bars);
    if (progression::isBarLineAt(section, meter, bars.end()))
    {
        return std::format("{} {}", repeatedBarsText, wholeBarsText(unselectedNames));
    }
    return unselectedNames.empty() ? repeatedBarsText
                                   : std::format("{} {}", repeatedBarsText, unselectedChordsText(unselectedNames));
}

constexpr std::string_view kInsideRepeat = "inside the repeat";
constexpr std::string_view kInsideFirstEnding = "inside the first ending";
constexpr std::string_view kBeforeFirstEnding = "before the first ending";

std::string dropHintNextTo(const std::string_view action, const std::string_view position,
                           const std::string_view beforeOrAfter, const std::optional<std::string>& neighbourName)
{
    if (!neighbourName)
    {
        return std::format("{} {}.", action, position);
    }
    return std::format("{} {}, {} {}.", action, position, beforeOrAfter, *neighbourName);
}

template <typename Slots>
std::optional<std::string> firstUnmovedChordName(const session::Section& section, std::span<const SlotText> slotTexts,
                                                 Slots&& slots, const std::span<const std::size_t> moved)
{
    for (const auto slot : slots)
    {
        if (!std::ranges::binary_search(moved, slot))
        {
            return chordNameAt(section, slotTexts, slot).value_or(kRestName);
        }
        if (progression::removingLeavesRest(section, slot))
        {
            return kRestName;
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<std::string> repeatDropHint(const session::Section& section, const std::span<const SlotText> slotTexts,
                                          const RowDrop drop, const std::string_view action,
                                          const std::span<const std::size_t> moved)
{
    if (!section.repeat || drop.kind != DropKind::Insert)
    {
        return std::nullopt;
    }
    const auto& repeat = *section.repeat;
    const bool joinsPreviousSlot = drop.segmentSource == progression::SegmentSource::PreviousSlot;
    const auto nameIn = [&](auto&& slots) { return firstUnmovedChordName(section, slotTexts, slots, moved); };
    const auto body = std::views::iota(repeat.startSlot, repeat.bodyEnd());
    const auto firstEnding = std::views::iota(repeat.bodyEnd(), repeat.end());
    if (drop.index == repeat.startSlot)
    {
        if (joinsPreviousSlot)
        {
            return std::format("{} before the repeat.", action);
        }
        return dropHintNextTo(action, kInsideRepeat, "before", nameIn(body));
    }
    if (drop.index == repeat.end())
    {
        if (!joinsPreviousSlot)
        {
            return std::format("{} after the repeat.", action);
        }
        if (repeat.hasEndings())
        {
            return dropHintNextTo(action, kInsideFirstEnding, "after", nameIn(firstEnding | std::views::reverse));
        }
        return dropHintNextTo(action, kInsideRepeat, "after", nameIn(body | std::views::reverse));
    }
    if (repeat.hasEndings() && drop.index == repeat.bodyEnd())
    {
        if (joinsPreviousSlot)
        {
            return dropHintNextTo(action, kBeforeFirstEnding, "after", nameIn(body | std::views::reverse));
        }
        return dropHintNextTo(action, kInsideFirstEnding, "before", nameIn(firstEnding));
    }
    return std::nullopt;
}

EndingLabels endingLabels(const std::int32_t passCount)
{
    const std::int32_t firstEndingLastPass = passCount - 1;
    return {.first = firstEndingLastPass == 1 ? "1." : std::format("1.–{}.", firstEndingLastPass),
            .last = std::format("{}.", passCount)};
}

std::optional<std::string> heldEndSignHint(const session::Section& section, const theory::Meter& songMeter,
                                           const std::size_t endSlot)
{
    if (!session::hasEndings(section) || endSlot == section.repeat->end())
    {
        return std::nullopt;
    }
    if (progression::movingRepeatEndRemovesEndings(section, endSlot))
    {
        return kHeldEndSignRemovesEndingsHint;
    }
    auto withMovedEndSign = section;
    progression::moveRepeatEnd(withMovedEndSign, endSlot);
    const auto barCount =
        progression::firstEndingBarCount(withMovedEndSign, session::sectionMeter(withMovedEndSign, songMeter));
    return std::format("Let go here to make the first ending {} {} long.", barCount, barCount == 1 ? "bar" : "bars");
}

std::optional<std::string> barErrorHint(const session::Section& section, const theory::Meter& songMeter,
                                        const SignKind kind)
{
    if (!section.repeat)
    {
        return std::nullopt;
    }
    const bool isStart = kind == SignKind::RepeatStart;
    const auto index = isStart ? section.repeat->startSlot : section.repeat->end();
    const auto barNumber = progression::enclosingBarNumberAt(section, session::sectionMeter(section, songMeter), index);
    if (!barNumber)
    {
        return std::nullopt;
    }
    return std::format("The repeat {} inside bar {}.", isStart ? "starts" : "ends", *barNumber);
}

std::string repeatSignHint(const bool playing, const std::optional<std::int32_t> passCount)
{
    if (playing)
    {
        return kRepeatWhilePlayingHint;
    }
    if (passCount)
    {
        return std::format("Plays {} times. Click to change how many. {}", *passCount, kDragSignHint);
    }
    return kDragSignHint;
}

std::string repeatHint(const session::Section& section, const theory::Meter& songMeter,
                       const std::span<const std::size_t> selected, const std::span<const SlotText> slotTexts,
                       const bool playing)
{
    if (playing)
    {
        return kRepeatWhilePlayingHint;
    }
    if (!progression::canChangeRepeat(section))
    {
        return kNothingToRepeatHint;
    }
    if (section.repeat)
    {
        return kRemoveRepeatHint;
    }
    return addHint(section, songMeter, selected, slotTexts);
}

} // namespace guitarcomposer::plugin
