// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/RepeatHint.h"

#include "engine/sketch/Repeat.h"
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
constexpr auto kEndingsGoHint = " Its endings go.";
constexpr auto kWholeBarsHint = " A repeat holds whole bars";
constexpr auto kRestName = "the rest";

std::string moveHint(const sketch::Repeat& repeat)
{
    return std::format("Moves the repeat to the selected chords. It still plays {} times.{}", repeat.passCount,
                       repeat.endings.empty() ? "" : kEndingsGoHint);
}

std::string barsText(const sketch::Section& section, const analysis::Meter& meter, const sketch::SlotRange bars)
{
    const double endBeats = section.startBeatsOf(bars.end());
    const std::int32_t first = analysis::barStartAt(meter, section.startBeatsOf(bars.first)).bar;
    const std::int32_t last =
        analysis::barStartAt(meter, endBeats).bar - (analysis::isOnBarLine(meter, endBeats) ? 1 : 0);
    return first == last ? std::format("Repeats bar {}.", first) : std::format("Repeats bars {}–{}.", first, last);
}

std::optional<std::string> chordNameAt(const sketch::Section& section, std::span<const SlotText> slotTexts,
                                       const std::size_t slot)
{
    if (sketch::isRestAt(section, slot) || slot >= slotTexts.size())
    {
        return std::nullopt;
    }
    return slotTexts[slot].label;
}

std::vector<std::string> chordsComingAlong(const sketch::Section& section, const sketch::SlotRange bars,
                                           const sketch::SlotRange selection, std::span<const SlotText> slotTexts)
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

std::string wholeBarsText(const std::vector<std::string>& comingAlong)
{
    if (comingAlong.empty())
    {
        return std::string(kWholeBarsHint) + ".";
    }
    return std::format("{}, so {} {} too.", kWholeBarsHint, text::listed(comingAlong),
                       comingAlong.size() == 1 ? "comes" : "come");
}

std::string addHint(const sketch::Section& section, const analysis::Meter& songMeter,
                    const std::span<const std::size_t> selected, const std::span<const SlotText> slotTexts)
{
    if (selected.empty())
    {
        return kRepeatSectionHint;
    }
    const auto selection = sketch::selectionSpan(section, selected);
    const auto bars = sketch::wholeBarsAround(section, songMeter, selection);
    const auto meter = sketch::sectionMeter(section, songMeter);
    if (bars == selection && sketch::isBarLineBoundary(section, meter, selection.end()))
    {
        return kRepeatHint;
    }
    return barsText(section, meter, bars) + wholeBarsText(chordsComingAlong(section, bars, selection, slotTexts));
}

std::string insideRepeatHint(const std::string_view action, const std::string_view beforeOrAfter,
                             const std::optional<std::string>& neighbourName)
{
    if (!neighbourName)
    {
        return std::format("{} inside the repeat.", action);
    }
    return std::format("{} inside the repeat, {} {}.", action, beforeOrAfter, *neighbourName);
}

template <typename Slots>
std::optional<std::string> firstUnmovedChordName(const sketch::Section& section, std::span<const SlotText> slotTexts,
                                                 Slots&& slots, const std::span<const std::size_t> moved)
{
    for (const auto slot : slots)
    {
        if (!std::ranges::binary_search(moved, slot))
        {
            return chordNameAt(section, slotTexts, slot).value_or(kRestName);
        }
        if (sketch::takingLeavesRest(section, slot))
        {
            return kRestName;
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<std::string> repeatDropHint(const sketch::Section& section, const std::span<const SlotText> slotTexts,
                                          const RowDrop drop, const std::string_view action,
                                          const std::span<const std::size_t> moved)
{
    if (!section.repeat || drop.kind != DropKind::Insert)
    {
        return std::nullopt;
    }
    const auto& repeat = *section.repeat;
    const bool beforeSign = drop.segmentSource == sketch::SegmentSource::PreviousSlot;
    const auto body = std::views::iota(repeat.startSlot, repeat.bodyEnd());
    if (drop.index == repeat.startSlot)
    {
        if (beforeSign)
        {
            return std::format("{} before the repeat.", action);
        }
        return insideRepeatHint(action, "before", firstUnmovedChordName(section, slotTexts, body, moved));
    }
    if (drop.index == repeat.bodyEnd())
    {
        if (!beforeSign)
        {
            return std::format("{} after the repeat.", action);
        }
        return insideRepeatHint(action, "after",
                                firstUnmovedChordName(section, slotTexts, body | std::views::reverse, moved));
    }
    return std::nullopt;
}

std::string repeatHint(const sketch::Section& section, const analysis::Meter& songMeter,
                       const std::span<const std::size_t> selected, const std::span<const SlotText> slotTexts,
                       const bool playing)
{
    if (playing)
    {
        return kRepeatWhilePlayingHint;
    }
    if (!sketch::canPressRepeat(section))
    {
        return kNothingToRepeatHint;
    }
    switch (sketch::repeatPressFor(section, selected))
    {
    case sketch::RepeatPress::Remove:
        return kRemoveRepeatHint;
    case sketch::RepeatPress::Move:
        return moveHint(*section.repeat);
    case sketch::RepeatPress::Add:
        break;
    }
    return addHint(section, songMeter, selected, slotTexts);
}

} // namespace guitarcomposer::plugin
