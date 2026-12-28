// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/ChordGrouping.h"

#include "engine/theory/Constants.h"
#include "engine/theory/chords/TriadsAndSevenths.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <ranges>
#include <set>
#include <tuple>
#include <utility>

namespace guitarcomposer::analysis
{
namespace
{

struct SoundingNote
{
    double start = 0.0;
    std::int32_t note = 0;
    double end = 0.0;

    [[nodiscard]] double length() const { return end - start; }

    auto operator<=>(const SoundingNote&) const = default;
};

constexpr double kTimeGridPerBeat = 1e6;

// Slightly over half, so notes that each overlap half of the next stay single notes.
constexpr double kMinRingingOverlapFraction = 0.51;

// Shorter than a 32nd note triplet, the fastest notes likely to be played one by one.
constexpr double kMaxStrumGapBeats = 0.08;

// A keyboard key must be released before it can be struck again.
constexpr double kMaxGapBeforeSameNoteBeats = kMaxStrumGapBeats;

// A player can play the first note of a bar slightly early.
// Shorter than a 32nd note, so the last 32nd note of a bar stays in its bar.
constexpr double kMaxEarlyStartBeats = 0.12;

constexpr std::int32_t kTriadPitchClassCount = 3;

// Two notes struck together are often part of a fingerpicked arpeggio.
constexpr std::size_t kMinStrummedNoteCount = 3;

// A bass line often has three notes that would make a sus chord, such as C, G and D.
constexpr std::size_t kMinSusChordNoteCount = 4;

double snapped(const double time)
{
    return std::round(time * kTimeGridPerBeat) / kTimeGridPerBeat;
}

bool isSounding(const NoteEvent& event)
{
    return event.note >= theory::kLowestMidiNote && event.note <= theory::kHighestMidiNote &&
           snapped(endBeats(event)) > snapped(event.startBeats);
}

std::vector<SoundingNote> soundingNotes(const std::span<const NoteEvent> events)
{
    auto notes = events | std::views::filter(&isSounding) |
                 std::views::transform(
                     [](const NoteEvent& event)
                     {
                         return SoundingNote{
                             .start = snapped(event.startBeats), .note = event.note, .end = snapped(endBeats(event))};
                     }) |
                 std::ranges::to<std::vector>();
    std::ranges::sort(notes);
    return notes;
}

bool startTogether(const SoundingNote& first, const SoundingNote& second)
{
    return second.start - first.start <= kMaxStrumGapBeats;
}

bool startAtSameTime(const SoundingNote& first, const SoundingNote& second)
{
    return first.start == second.start;
}

theory::PitchClassSet pitchClassesOf(const std::span<const SoundingNote> notes)
{
    return theory::PitchClassSet::of(notes | std::views::transform(&SoundingNote::note));
}

std::vector<theory::PitchClassSet> triadAndSeventhPitchClasses()
{
    std::vector<theory::PitchClassSet> pitchClasses;
    for (const auto& [quality, formula] : theory::triadAndSeventhFormulas())
    {
        const auto pitchClassesOnC = theory::pitchClassMask(formula);
        for (std::int32_t root = 0; root < theory::kSemitonesPerOctave; ++root)
        {
            pitchClasses.push_back(pitchClassesOnC.transposed(root));
        }
    }
    return pitchClasses;
}

bool isTriadOrSeventh(const theory::PitchClassSet pitchClasses)
{
    static const auto kTriadsAndSevenths = triadAndSeventhPitchClasses();
    return std::ranges::contains(kTriadsAndSevenths, pitchClasses);
}

// A sus2 chord has the same notes as a sus4 chord on its fifth.
bool isSusChord(const theory::PitchClassSet pitchClasses)
{
    static const std::array kSusChordsOnC{
        theory::pitchClassMask(std::array{theory::kPerfectUnison, theory::kPerfectFourth, theory::kPerfectFifth}),
        theory::pitchClassMask(
            std::array{theory::kPerfectUnison, theory::kPerfectFourth, theory::kPerfectFifth, theory::kMinorSeventh})};
    return std::ranges::any_of(std::views::iota(0, theory::kSemitonesPerOctave), [pitchClasses](const std::int32_t root)
                               { return std::ranges::contains(kSusChordsOnC, pitchClasses.transposed(-root)); });
}

bool isTriad(const theory::PitchClassSet pitchClasses)
{
    return pitchClasses.size() == kTriadPitchClassCount && isTriadOrSeventh(pitchClasses);
}

// Diminished and augmented triads have no perfect fifth.
bool isMajorOrMinorTriad(const theory::PitchClassSet pitchClasses)
{
    const auto fifthsAbove = pitchClasses.transposed(theory::kPerfectFifth.semitones());
    return isTriad(pitchClasses) && !(pitchClasses & fifthsAbove).empty();
}

// Two tracks can play the same notes.
std::set<std::int32_t> noteNumbersOf(const std::span<const SoundingNote> notes)
{
    return notes | std::views::transform(&SoundingNote::note) | std::ranges::to<std::set>();
}

bool allSoundAt(const std::span<const SoundingNote> notes, const double time)
{
    return std::ranges::all_of(notes, [time](const SoundingNote& note) { return note.end > time; });
}

bool ringsWithAny(const SoundingNote& held, const std::span<const SoundingNote> struckNotes)
{
    return std::ranges::any_of(struckNotes,
                               [&held](const SoundingNote& struck)
                               {
                                   const double overlap = std::min(held.end, struck.end) - struck.start;
                                   return overlap >
                                          kMinRingingOverlapFraction * std::min(held.length(), struck.length());
                               });
}

bool isStruckAgainWithinMaxGap(const SoundingNote& note, const std::span<const SoundingNote> laterNotes)
{
    const auto startsWithinMaxGap = [&note](const SoundingNote& later)
    { return snapped(later.start - note.end) <= kMaxGapBeforeSameNoteBeats; };
    return std::ranges::contains(laterNotes | std::views::take_while(startsWithinMaxGap), note.note,
                                 &SoundingNote::note);
}

struct Onset
{
    double time = 0.0;
    double barStart = 0.0;
    bool isFirstInBar = true;
    std::vector<SoundingNote> struckNotes;
    std::vector<SoundingNote> ringingNotes;

    [[nodiscard]] bool isSingleNote() const { return noteNumbersOf(struckNotes).size() == 1; }
    [[nodiscard]] bool isStrum() const { return noteNumbersOf(struckNotes).size() >= kMinStrummedNoteCount; }
};

std::vector<std::span<const SoundingNote>> notesByOnset(const std::span<const SoundingNote> notes)
{
    std::vector<std::span<const SoundingNote>> onsets;
    for (const auto struckNotes : notes | std::views::chunk_by(&startTogether))
    {
        if (allSoundAt(struckNotes, struckNotes.back().start))
        {
            onsets.emplace_back(struckNotes);
        }
        else
        {
            std::ranges::copy(struckNotes | std::views::chunk_by(&startAtSameTime), std::back_inserter(onsets));
        }
    }
    return onsets;
}

std::vector<Onset> onsetsOf(const std::span<const SoundingNote> notes, const theory::Meter& meter)
{
    std::vector<Onset> onsets;
    std::vector<SoundingNote> held;
    for (const auto struckNotes : notesByOnset(notes))
    {
        const double time = struckNotes.front().start;
        std::erase_if(held, [time](const SoundingNote& note) { return note.end <= time; });
        const std::span laterNotes(struckNotes.end(), notes.end());
        const auto isRinging = [&](const SoundingNote& note)
        { return ringsWithAny(note, struckNotes) || isStruckAgainWithinMaxGap(note, laterNotes); };
        auto ringing = held | std::views::filter(isRinging);
        const double barStart = snapped(theory::barStartAt(meter, time + kMaxEarlyStartBeats).beats);
        onsets.push_back({.time = time,
                          .barStart = barStart,
                          .isFirstInBar = onsets.empty() || onsets.back().barStart != barStart,
                          .struckNotes = struckNotes | std::ranges::to<std::vector>(),
                          .ringingNotes = ringing | std::ranges::to<std::vector>()});
        std::ranges::copy(struckNotes, std::back_inserter(held));
    }
    return onsets;
}

std::vector<SoundingNote> soundingNotesAt(const Onset& onset)
{
    auto notes = onset.ringingNotes;
    std::ranges::copy(onset.struckNotes, std::back_inserter(notes));
    return notes;
}

class ChordCandidate
{
  public:
    explicit ChordCandidate(const Onset& first)
        : barStart_(first.barStart),
          firstBassNote_(std::ranges::min(soundingNotesAt(first) | std::views::transform(&SoundingNote::note)))
    {
        append(soundingNotesAt(first));
        hasStrum_ = first.isStrum();
        hasOnlySingleNotes_ = noteNumbers_.size() == 1;
        hasOnlySingleNotesBesidesBass_ = hasAtMostOneNoteBesidesBass(first);
    }

    bool tryAdd(const Onset& onset)
    {
        if (!onset.isStrum())
        {
            eraseNotesStruckAgain(onset);
        }
        if (!ringsOnThrough(onset))
        {
            if (!canJoin(onset))
            {
                return false;
            }
            ringsTogether_ =
                ringsTogether_ && repeatsChordNotes(onset) && (!onset.ringingNotes.empty() || repeatsSingleNote(onset));
        }
        append(onset.struckNotes);
        hasStrum_ = hasStrum_ || onset.isStrum();
        hasOnlySingleNotes_ = hasOnlySingleNotes_ && onset.isSingleNote();
        hasOnlySingleNotesBesidesBass_ = hasOnlySingleNotesBesidesBass_ && hasAtMostOneNoteBesidesBass(onset);
        isBassSounding_ = isBassSoundingAt(onset);
        return true;
    }

    [[nodiscard]] bool formsChord() const
    {
        return isTriadOrSeventh(pitchClasses_) ||
               (noteNumbers_.size() >= kMinSusChordNoteCount && isSusChord(pitchClasses_)) ||
               (isBassSounding_ && isMajorOrMinorTriad(pitchClassesWithoutBass()));
    }

    [[nodiscard]] bool ringsTogether() const { return ringsTogether_ && noteNumbers_.size() > 1; }
    [[nodiscard]] bool isBassSounding() const { return isBassSounding_; }

  private:
    void append(const std::span<const SoundingNote> notes)
    {
        std::ranges::copy(notes, std::back_inserter(notesRequiredToRing_));
        std::ranges::copy(notes | std::views::transform(&SoundingNote::note),
                          std::inserter(noteNumbers_, noteNumbers_.end()));
        pitchClasses_ = pitchClasses_ | pitchClassesOf(notes);
    }

    void eraseNotesStruckAgain(const Onset& onset)
    {
        const bool chordStartsInSameBar = barStart_ == onset.barStart;
        std::erase_if(notesRequiredToRing_,
                      [&](const SoundingNote& note)
                      {
                          const bool noteStartsInSameBar = snapped(note.start + kMaxEarlyStartBeats) >= onset.barStart;
                          return (chordStartsInSameBar || noteStartsInSameBar) &&
                                 isStruckAgainWithinMaxGap(note, onset.struckNotes);
                      });
    }

    [[nodiscard]] bool repeatsSingleNote(const Onset& onset) const
    {
        return notesRequiredToRing_.empty() && onset.isSingleNote();
    }

    [[nodiscard]] bool ringsOnThrough(const Onset& onset) const
    {
        if (onset.ringingNotes.empty())
        {
            return false;
        }
        const bool allRequiredNotesRing = std::ranges::includes(onset.ringingNotes, notesRequiredToRing_);
        return allRequiredNotesRing ||
               (!onset.isStrum() && noteNumbersOf(onset.ringingNotes).size() > 1 &&
                pitchClassesOf(onset.struckNotes).isSubsetOf(pitchClassesOf(onset.ringingNotes)));
    }

    [[nodiscard]] bool canJoin(const Onset& onset) const
    {
        if (onset.barStart != barStart_ || (onset.isStrum() && !repeatsNotesAfterBassEnded(onset)) ||
            (hasStrum_ && onset.ringingNotes.empty()))
        {
            return false;
        }
        return repeatsChordNotes(onset) || canAddNewNotes(onset);
    }

    [[nodiscard]] bool canAddNewNotes(const Onset& onset) const
    {
        if (ringsBelowHighestStruckNote(onset))
        {
            return true;
        }
        if (!isBassSoundingAt(onset) && !hasOnlySingleNotes_)
        {
            return false;
        }
        const auto pitchClassesAfter = pitchClasses_ | pitchClassesOf(onset.struckNotes);
        if (isMajorOrMinorTriad(pitchClasses_))
        {
            return onset.isSingleNote() && isTriadOrSeventh(pitchClassesAfter);
        }
        return onset.isSingleNote() || pitchClassesAfter.size() < kTriadPitchClassCount || isTriad(pitchClassesAfter) ||
               completesTriadWithoutBass(onset);
    }

    [[nodiscard]] bool repeatsChordNotes(const Onset& onset) const
    {
        return pitchClassesOf(onset.struckNotes).isSubsetOf(pitchClasses_);
    }

    // A fingerpicked pattern can strike its bass and two more notes together again.
    [[nodiscard]] bool repeatsNotesAfterBassEnded(const Onset& onset) const
    {
        return !onset.ringingNotes.empty() &&
               !std::ranges::contains(onset.ringingNotes, firstBassNote_, &SoundingNote::note) &&
               std::ranges::includes(noteNumbers_, noteNumbersOf(onset.struckNotes));
    }

    // A bass line can move under a held high note.
    [[nodiscard]] bool ringsBelowHighestStruckNote(const Onset& onset) const
    {
        const std::int32_t highest = std::ranges::max(onset.struckNotes | std::views::transform(&SoundingNote::note));
        return std::ranges::any_of(onset.ringingNotes, [&](const SoundingNote& ringing)
                                   { return ringing.note != firstBassNote_ && ringing.note < highest; });
    }

    [[nodiscard]] bool completesTriadWithoutBass(const Onset& onset) const
    {
        return hasOnlySingleNotesBesidesBass_ && isBassSoundingAt(onset) &&
               isMajorOrMinorTriad(pitchClassesWithoutBass() | pitchClassesOf(onset.struckNotes));
    }

    [[nodiscard]] bool isBassSoundingAt(const Onset& onset) const
    {
        return std::ranges::contains(onset.ringingNotes, firstBassNote_, &SoundingNote::note) ||
               std::ranges::contains(onset.struckNotes, firstBassNote_, &SoundingNote::note);
    }

    [[nodiscard]] bool hasAtMostOneNoteBesidesBass(const Onset& onset) const
    {
        auto noteNumbers = noteNumbersOf(onset.struckNotes);
        noteNumbers.erase(firstBassNote_);
        return noteNumbers.size() <= 1;
    }

    [[nodiscard]] theory::PitchClassSet pitchClassesWithoutBass() const
    {
        return theory::PitchClassSet::of(
            noteNumbers_ | std::views::filter([this](const std::int32_t note) { return note != firstBassNote_; }));
    }

    double barStart_;
    std::int32_t firstBassNote_;
    std::vector<SoundingNote> notesRequiredToRing_;
    std::set<std::int32_t> noteNumbers_;
    theory::PitchClassSet pitchClasses_;
    bool isBassSounding_ = true;
    bool hasStrum_ = false;
    bool hasOnlySingleNotes_ = false;
    bool hasOnlySingleNotesBesidesBass_ = false;
    bool ringsTogether_ = true;
};

theory::PitchClassSet pitchClassesOf(const std::span<const Onset> onsets)
{
    theory::PitchClassSet pitchClasses;
    for (const auto& onset : onsets)
    {
        pitchClasses = pitchClasses | pitchClassesOf(soundingNotesAt(onset));
    }
    return pitchClasses;
}

bool areDifferentTriads(const std::span<const Onset> first, const std::span<const Onset> second)
{
    const auto firstPitchClasses = pitchClassesOf(first);
    const auto secondPitchClasses = pitchClassesOf(second);
    return firstPitchClasses != secondPitchClasses && isTriad(firstPitchClasses) && isTriad(secondPitchClasses);
}

bool changesTriad(const std::span<const Onset> onsets, const bool isBassSounding)
{
    const std::size_t half = onsets.size() / 2;
    const bool changesHalfway = onsets.size() % 2 == 0 && areDifferentTriads(onsets.first(half), onsets.subspan(half));
    // After an arpeggio's bass fades, the notes still ringing can make another triad.
    return changesHalfway || (isBassSounding && areDifferentTriads(onsets.first(onsets.size() - 1), onsets.last(1)));
}

struct Partition
{
    std::size_t firstChordOnsetCount = 0;
    std::size_t chordCount = 0;
    std::size_t firstInBarChordCount = 0;
    std::size_t sumOfSquaredOnsetCounts = 0;
};

// The sum of squares is smallest when the chords share the onsets evenly.
bool isBetter(const Partition& partition, const Partition& other)
{
    return std::tie(partition.chordCount, other.firstInBarChordCount, partition.sumOfSquaredOnsetCounts,
                    other.firstChordOnsetCount) < std::tie(other.chordCount, partition.firstInBarChordCount,
                                                           other.sumOfSquaredOnsetCounts,
                                                           partition.firstChordOnsetCount);
}

std::vector<std::size_t> chordOnsetCounts(const std::span<const Onset> onsets)
{
    ChordCandidate candidate(onsets.front());
    std::vector<std::size_t> counts{1};
    for (std::size_t index = 1; index < onsets.size() && candidate.tryAdd(onsets[index]); ++index)
    {
        const std::size_t count = index + 1;
        if (candidate.ringsTogether() ||
            (candidate.formsChord() && !changesTriad(onsets.first(count), candidate.isBassSounding())))
        {
            counts.push_back(count);
        }
    }
    return counts;
}

// A longer chord can use up notes the next one needs.
std::vector<Partition> bestPartitions(const std::span<const Onset> onsets)
{
    std::vector<Partition> best(onsets.size() + 1);
    for (std::size_t firstOnsetIndex = onsets.size(); firstOnsetIndex-- > 0;)
    {
        const auto partitionWith = [&](const std::size_t count)
        {
            const auto& remaining = best[firstOnsetIndex + count];
            return Partition{.firstChordOnsetCount = count,
                             .chordCount = remaining.chordCount + 1,
                             .firstInBarChordCount =
                                 remaining.firstInBarChordCount + (onsets[firstOnsetIndex].isFirstInBar ? 1 : 0),
                             .sumOfSquaredOnsetCounts = remaining.sumOfSquaredOnsetCounts + count * count};
        };
        const auto counts = chordOnsetCounts(onsets.subspan(firstOnsetIndex));
        best[firstOnsetIndex] = std::ranges::min(counts | std::views::transform(partitionWith), &isBetter);
    }
    return best;
}

NoteGroup noteGroupOf(const std::span<const Onset> onsets)
{
    auto notes = onsets.front().ringingNotes;
    for (const auto& onset : onsets)
    {
        std::ranges::copy(onset.struckNotes, std::back_inserter(notes));
    }
    const double start = onsets.front().time;
    const double end = std::ranges::max(notes | std::views::transform(&SoundingNote::end));
    return {.startBeats = start,
            .lengthBeats = end - start,
            .notes = noteNumbersOf(notes) | std::ranges::to<std::vector>()};
}

std::vector<NoteGroup> noteGroupsOf(const std::span<const Onset> onsets)
{
    const auto best = bestPartitions(onsets);
    std::vector<NoteGroup> groups;
    std::size_t onsetIndex = 0;
    while (onsetIndex < onsets.size())
    {
        const std::size_t count = best[onsetIndex].firstChordOnsetCount;
        auto& group = groups.emplace_back(noteGroupOf(onsets.subspan(onsetIndex, count)));
        onsetIndex += count;
        if (onsetIndex < onsets.size())
        {
            group.lengthBeats = std::min(group.lengthBeats, onsets[onsetIndex].time - group.startBeats);
        }
    }
    return groups;
}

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

std::vector<NoteGroup> groupNotes(const std::span<const NoteEvent> events, const theory::Meter& meter)
{
    return noteGroupsOf(onsetsOf(soundingNotes(events), meter));
}

Detection detectChords(const std::span<const NoteEvent> events, const theory::Meter& meter,
                       const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto groups = groupNotes(events, meter);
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
