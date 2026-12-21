// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/ChordGrouping.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/PitchClassSet.h"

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
    std::int32_t note = 0;
};

struct SoundingNote
{
    double start = 0.0;
    double end = 0.0;
    std::int32_t note = 0;

    [[nodiscard]] double length() const { return end - start; }
};

constexpr double kTimeGridPerBeat = 1e6;

// A note that already rings with others goes on ringing with a slightly smaller overlap,
// so an overlap of exactly half doesn't end it.
constexpr double kMinRingingOverlapFraction = 0.51;
constexpr double kMinContinuedRingingOverlapFraction = 0.49;

// Shorter than a 32nd note triplet, the fastest notes likely to be played one by one.
constexpr double kMaxStrumGapBeats = 0.08;

constexpr std::int32_t kMinChordPitchClassCount = 3;

double snapped(const double time)
{
    return std::round(time * kTimeGridPerBeat) / kTimeGridPerBeat;
}

bool isSounding(const NoteEvent& event)
{
    return event.note >= theory::kLowestMidiNote && event.note <= theory::kHighestMidiNote &&
           snapped(event.startBeats + event.durationBeats) > snapped(event.startBeats);
}

std::vector<SoundingNote> soundingNotes(const std::span<const NoteEvent> events)
{
    auto notes = events | std::views::filter(&isSounding) |
                 std::views::transform(
                     [](const NoteEvent& event)
                     {
                         return SoundingNote{.start = snapped(event.startBeats),
                                             .end = snapped(event.startBeats + event.durationBeats),
                                             .note = event.note};
                     }) |
                 std::ranges::to<std::vector>();
    std::ranges::sort(notes, {}, [](const SoundingNote& note) { return std::tuple(note.start, note.note); });
    return notes;
}

bool ringTogether(const SoundingNote& first, const SoundingNote& second, const double minOverlapFraction)
{
    const double overlap = std::min(first.end, second.end) - std::max(first.start, second.start);
    return overlap > minOverlapFraction * std::min(first.length(), second.length());
}

auto notesStartingWhileHeld(const SoundingNote& held, const std::span<const SoundingNote> later)
{
    return later | std::views::take_while([&held](const SoundingNote& note) { return note.start < held.end; });
}

bool ringsWithLaterNote(const SoundingNote& held, const std::span<const SoundingNote> later,
                        const double minOverlapFraction)
{
    return std::ranges::any_of(notesStartingWhileHeld(held, later),
                               [&](const SoundingNote& note) { return ringTogether(held, note, minOverlapFraction); });
}

bool startTogether(const SoundingNote& first, const SoundingNote& second)
{
    return second.start - first.start <= kMaxStrumGapBeats;
}

bool makesChord(const std::span<const SoundingNote> struckNotes)
{
    return theory::PitchClassSet::of(struckNotes | std::views::transform(&SoundingNote::note)).size() >=
           kMinChordPitchClassCount;
}

struct RingingNote
{
    SoundingNote* note = nullptr;
    bool ringsWithLaterNote = false;
};

bool ringsOn(const RingingNote& ringing, const std::span<const SoundingNote> later)
{
    return ringsWithLaterNote(*ringing.note, later,
                              ringing.ringsWithLaterNote ? kMinContinuedRingingOverlapFraction
                                                         : kMinRingingOverlapFraction);
}

bool canReplace(const std::span<const SoundingNote> struckNotes, const RingingNote& ringing)
{
    return makesChord(struckNotes) || !ringing.ringsWithLaterNote;
}

void trimLegatoOverlaps(std::vector<SoundingNote>& notes)
{
    std::vector<RingingNote> ringingNotes;
    for (const auto struckNotes : notes | std::views::chunk_by(&startTogether))
    {
        const double time = struckNotes.front().start;
        std::erase_if(ringingNotes, [&](const RingingNote& ringing) { return ringing.note->end <= time; });
        const std::span<const SoundingNote> struckAndLaterNotes(struckNotes.begin(), notes.end());
        const bool noneRingOn = std::ranges::none_of(ringingNotes, [&](const RingingNote& ringing)
                                                     { return ringsOn(ringing, struckAndLaterNotes); });
        for (const auto& ringing : ringingNotes)
        {
            // The chord can change while its bass note rings on.
            if (noneRingOn || (!ringsOn(ringing, struckAndLaterNotes) && canReplace(struckNotes, ringing)))
            {
                ringing.note->end = time;
            }
        }
        const auto later = struckAndLaterNotes.subspan(struckNotes.size());
        for (auto& note : struckNotes)
        {
            ringingNotes.push_back(
                {.note = &note, .ringsWithLaterNote = ringsWithLaterNote(note, later, kMinRingingOverlapFraction)});
        }
    }
}

std::vector<NoteChange> noteChanges(const std::span<const SoundingNote> notes)
{
    std::vector<NoteChange> changes;
    for (const auto& note : notes)
    {
        changes.push_back({.time = note.start, .pressed = true, .note = note.note});
        changes.push_back({.time = note.end, .pressed = false, .note = note.note});
    }
    std::ranges::sort(changes, {},
                      [](const NoteChange& change) { return std::tuple(change.time, change.pressed, change.note); });
    return changes;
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

    static bool sameTimeAs(const NoteChange& first, const NoteChange& second) { return first.time == second.time; }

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
        if (std::ranges::all_of(counts_, [](const std::int32_t count) { return count == 0; }))
        {
            closeCurrent(change.time);
        }
    }

    [[nodiscard]] Action actionFor(const std::vector<std::int32_t>& held) const
    {
        if (!groupOpen_)
        {
            return Action::Start;
        }
        if (const auto stillHeld = [&](const std::int32_t note) { return std::ranges::contains(held, note); };
            !std::ranges::all_of(previousHeld_, stillHeld))
        {
            const auto kept = theory::PitchClassSet::of(previousHeld_ | std::views::filter(stillHeld));
            const auto isNewPitchClass = [&](const std::int32_t note)
            { return !std::ranges::contains(previousHeld_, note) && !kept.contains(note); };
            return std::ranges::any_of(held, isNewPitchClass) ? Action::Start : Action::Keep;
        }
        return previousHeld_.size() < held.size() ? Action::Grow : Action::Keep;
    }

    [[nodiscard]] std::vector<std::int32_t> heldNotes() const
    {
        std::vector<std::int32_t> held;
        for (std::int32_t note = 0; note < theory::kMidiNoteCount; ++note)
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

    std::array<std::int32_t, theory::kMidiNoteCount> counts_{};
    std::vector<std::int32_t> previousHeld_;
    bool groupOpen_ = false;
    std::vector<NoteGroup> groups_;
};

theory::ChordName nameOf(const NoteGroup& group, const theory::Catalogue& catalogue,
                         const theory::SpellingContext& context, const theory::DisplayOptions& options)
{
    return *theory::nameNotes(theory::NoteInput::fromMidi(group.notes), catalogue, context, options);
}

theory::ScaleInput scaleInputOf(const std::span<const NoteEvent> events, const std::span<const NoteGroup> groups,
                                const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    theory::ScaleInput input;
    input.notes =
        theory::PitchClassSet::of(events | std::views::filter(&isSounding) | std::views::transform(&NoteEvent::note));
    for (const auto& group : groups)
    {
        input.chords.push_back(nameOf(group, catalogue, {}, options).chord);
    }
    return input;
}

} // namespace

std::vector<NoteGroup> groupNotes(const std::span<const NoteEvent> events)
{
    auto notes = soundingNotes(events);
    trimLegatoOverlaps(notes);
    return HeldNotes().replay(noteChanges(notes));
}

Detection detectChords(const std::span<const NoteEvent> events, const theory::Catalogue& catalogue,
                       const theory::DisplayOptions& options)
{
    const auto groups = groupNotes(events);
    auto scales = theory::findScales({.input = scaleInputOf(events, groups, catalogue, options)}, catalogue);
    const theory::SpellingContext key{.key = scales.empty() ? std::nullopt : std::optional(scales.front().scale)};
    Detection detection{.chords = {}, .scales = std::move(scales)};
    for (const auto& group : groups)
    {
        detection.chords.push_back({.startBeats = group.startBeats,
                                    .lengthBeats = group.lengthBeats,
                                    .name = nameOf(group, catalogue, key, options),
                                    .notes = group.notes});
    }
    return detection;
}

} // namespace guitarcomposer::analysis
