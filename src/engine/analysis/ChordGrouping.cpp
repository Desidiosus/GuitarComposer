// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/ChordGrouping.h"

#include "engine/theory/Constants.h"
#include "engine/theory/PitchClassSet.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <tuple>
#include <utility>

namespace guitarcomposer::analysis
{
namespace
{

struct NoteChange
{
    double time = 0.0;
    bool pressed = false;
    int note = 0;
};

constexpr double kTimeGridPerBeat = 1e6;

double snapped(const double time)
{
    return std::round(time * kTimeGridPerBeat) / kTimeGridPerBeat;
}

bool isSounding(const NoteEvent& event)
{
    return event.note >= theory::kLowestMidiNote && event.note <= theory::kHighestMidiNote &&
           snapped(event.startBeats + event.durationBeats) > snapped(event.startBeats);
}

std::vector<NoteChange> noteChanges(const std::span<const NoteEvent> events)
{
    std::vector<NoteChange> changes;
    for (const auto& event : events | std::views::filter(&isSounding))
    {
        changes.push_back({.time = snapped(event.startBeats), .pressed = true, .note = event.note});
        changes.push_back(
            {.time = snapped(event.startBeats + event.durationBeats), .pressed = false, .note = event.note});
    }
    std::ranges::sort(changes, {}, [](const NoteChange& change)
                      { return std::tuple(change.time, change.pressed, change.note); });
    return changes;
}

theory::PitchClassSet pitchClassesOf(std::ranges::input_range auto&& notes)
{
    theory::PitchClassSet pitchClasses;
    for (const int note : notes)
    {
        pitchClasses = pitchClasses.with(note);
    }
    return pitchClasses;
}

class HeldNotes
{
  public:
    std::vector<NoteGroup> replay(const std::vector<NoteChange>& changes)
    {
        for (const auto& sameTime : changes | std::views::chunk_by(&sameTimeAs))
        {
            for (const auto& change : sameTime | std::views::filter(&isRelease))
            {
                release(change);
            }
            auto presses = sameTime | std::views::filter(&NoteChange::pressed);
            for (const auto& change : presses)
            {
                ++counts_[static_cast<std::size_t>(change.note)];
            }
            if (!presses.empty())
            {
                press(sameTime.front().time);
            }
        }
        return std::move(groups_);
    }

  private:
    enum class Action : std::uint8_t
    {
        Keep,
        Grow,
        Start
    };

    static bool isRelease(const NoteChange& change) { return !change.pressed; }

    static bool sameTimeAs(const NoteChange& first, const NoteChange& second)
    {
        return first.time == second.time;
    }

    void press(const double time)
    {
        auto held = heldNotes();
        switch (actionFor(held))
        {
        case Action::Start:
            closeCurrent(time);
            groups_.push_back({.startBeats = time, .lengthBeats = 0.0, .notes = held});
            groupOpen_ = true;
            break;
        case Action::Grow:
            groups_.back().notes = held;
            break;
        case Action::Keep:
            break;
        }
        previousHeld_ = std::move(held);
    }

    void release(const NoteChange& change)
    {
        if (auto& count = counts_[static_cast<std::size_t>(change.note)]; count > 0)
        {
            --count;
        }
        if (std::ranges::all_of(counts_, [](const int count) { return count == 0; }))
        {
            closeCurrent(change.time);
        }
    }

    [[nodiscard]] Action actionFor(const std::vector<int>& held) const
    {
        if (!groupOpen_)
        {
            return Action::Start;
        }
        if (const auto stillHeld = [&](const int note) { return std::ranges::contains(held, note); };
            !std::ranges::all_of(previousHeld_, stillHeld))
        {
            const auto kept = pitchClassesOf(previousHeld_ | std::views::filter(stillHeld));
            const auto isNewPitchClass = [&](const int note)
            { return !std::ranges::contains(previousHeld_, note) && !kept.contains(note); };
            return std::ranges::any_of(held, isNewPitchClass) ? Action::Start : Action::Keep;
        }
        return previousHeld_.size() < held.size() ? Action::Grow : Action::Keep;
    }

    [[nodiscard]] std::vector<int> heldNotes() const
    {
        std::vector<int> held;
        for (int note = 0; note < theory::kMidiNoteCount; ++note)
        {
            if (counts_[static_cast<std::size_t>(note)] > 0)
            {
                held.push_back(note);
            }
        }
        return held;
    }

    void closeCurrent(const double time)
    {
        if (groupOpen_)
        {
            groups_.back().lengthBeats = time - groups_.back().startBeats;
        }
        groupOpen_ = false;
    }

    std::array<int, theory::kMidiNoteCount> counts_{};
    std::vector<int> previousHeld_;
    bool groupOpen_ = false;
    std::vector<NoteGroup> groups_;
};

theory::ChordName nameOf(const NoteGroup& group, const theory::Catalogue& catalogue,
                         const theory::SpellingContext& context, const theory::DisplayOptions& options)
{
    return *theory::nameNotes(theory::NoteInput::fromMidi(group.notes), catalogue, context, options);
}

theory::ScaleMaterial scaleMaterial(const std::span<const NoteEvent> events,
                                    const std::span<const NoteGroup> groups,
                                    const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    theory::ScaleMaterial material;
    material.notes =
        pitchClassesOf(events | std::views::filter(&isSounding) | std::views::transform(&NoteEvent::note));
    for (const auto& group : groups)
    {
        material.chords.push_back(nameOf(group, catalogue, {}, options).chord);
    }
    return material;
}

} // namespace

std::vector<NoteGroup> groupNotes(const std::span<const NoteEvent> events)
{
    return HeldNotes().replay(noteChanges(events));
}

Detection detectChords(const std::span<const NoteEvent> events, const theory::Catalogue& catalogue,
                       const theory::DisplayOptions& options)
{
    const auto groups = groupNotes(events);
    auto scales =
        theory::findScales({.material = scaleMaterial(events, groups, catalogue, options)}, catalogue);
    const theory::SpellingContext key{.key = scales.empty() ? std::nullopt
                                                            : std::optional(scales.front().scale)};
    Detection detection{.chords = {}, .scales = std::move(scales)};
    for (const auto& group : groups)
    {
        detection.chords.push_back({.startBeats = group.startBeats,
                                    .lengthBeats = group.lengthBeats,
                                    .name = nameOf(group, catalogue, key, options)});
    }
    return detection;
}

} // namespace guitarcomposer::analysis
