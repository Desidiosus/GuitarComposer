// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/RepeatHint.h"

#include "engine/sketch/Repeat.h"
#include "engine/text/Join.h"

#include <cstdint>
#include <format>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kRepeatWhilePlayingHint = "Stop playback to change the repeat.";
constexpr auto kNothingToRepeatHint = "Add chords to repeat them.";
constexpr auto kRemoveRepeatHint = "Removes the repeat. The chords stay.";
constexpr auto kRepeatHint = "Repeats the selected chords. Shift+click a chord to select a run.";
constexpr auto kRepeatSectionHint = "Repeats the whole section. Select chords to repeat only those.";
constexpr auto kEndingsGoHint = " Its endings go.";
constexpr auto kWholeBarsHint = " A repeat holds whole bars";

std::string moveHint(const sketch::Repeat& repeat)
{
    return std::format("Moves the repeat to the selected chords. It still plays {} times.{}", repeat.passCount,
                       repeat.endings.empty() ? "" : kEndingsGoHint);
}

std::string barsText(const sketch::Section& section, const analysis::Meter& meter, const sketch::SlotRun bars)
{
    const double endBeats = section.startBeatsOf(bars.end());
    const std::int32_t first = analysis::barStartAt(meter, section.startBeatsOf(bars.first)).bar;
    const std::int32_t last =
        analysis::barStartAt(meter, endBeats).bar - (analysis::isOnBarLine(meter, endBeats) ? 1 : 0);
    return first == last ? std::format("Repeats bar {}.", first) : std::format("Repeats bars {}–{}.", first, last);
}

std::vector<std::string> chordsComingAlong(const sketch::Section& section, const sketch::SlotRun bars,
                                           const sketch::SlotRun run, std::span<const SlotText> slotTexts)
{
    std::vector<std::string> names;
    for (std::size_t slot = bars.first; slot < bars.end(); ++slot)
    {
        if (!run.contains(slot) && !sketch::isRestAt(section, slot) && slot < slotTexts.size())
        {
            names.push_back(slotTexts[slot].label);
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
    const auto run = sketch::selectedRun(section, selected);
    const auto bars = sketch::barRunAround(section, songMeter, run);
    const auto meter = sketch::sectionMeter(section, songMeter);
    if (bars == run && sketch::isBarLineBoundary(section, meter, run.end()))
    {
        return kRepeatHint;
    }
    return barsText(section, meter, bars) + wholeBarsText(chordsComingAlong(section, bars, run, slotTexts));
}

} // namespace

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
