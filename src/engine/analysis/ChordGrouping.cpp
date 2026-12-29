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
#include <cstdlib>
#include <functional>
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

// Shorter than the difference between an eighth note and an eighth note triplet.
constexpr double kMaxRhythmDifferenceBeats = 0.12;

constexpr std::int32_t kUnitsPerCompoundBeat = 3;
constexpr std::int32_t kMinCompoundDenominator = 8;

// Two notes struck together are often part of a fingerpicked arpeggio.
constexpr std::size_t kMinStrummedNoteCount = 3;

// A bass line often has three notes that would make a sus chord, such as C, G and D.
constexpr std::size_t kMinSusChordNoteCount = 4;

// A player can release a chord after the next one starts.
constexpr double kMaxLateReleaseBeats = 0.2;

// A player can release some notes of a chord early.
constexpr std::size_t kMinSoundingChordNoteCount = 2;

constexpr double kMaxMelodyNoteLengthRatio = 2.0 / 3.0;

constexpr std::int32_t kMaxStepSemitones = 2;

// Fewer chord notes would turn melodies and scale runs into chords.
constexpr std::size_t kMinChordOnsetsPerPassingTone = 3;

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

bool ringTogether(const SoundingNote& first, const SoundingNote& second)
{
    const double overlap = std::min(first.end, second.end) - std::max(first.start, second.start);
    return overlap > kMinRingingOverlapFraction * std::min(first.length(), second.length());
}

bool ringsWithAny(const SoundingNote& note, const std::span<const SoundingNote> others)
{
    return std::ranges::any_of(others, [&note](const SoundingNote& other) { return ringTogether(note, other); });
}

bool isStruckAgainWithinMaxGap(const SoundingNote& note, const std::span<const SoundingNote> laterNotes)
{
    const auto startsWithinMaxGap = [&note](const SoundingNote& later)
    { return snapped(later.start - note.end) <= kMaxGapBeforeSameNoteBeats; };
    return std::ranges::contains(laterNotes | std::views::take_while(startsWithinMaxGap), note.note,
                                 &SoundingNote::note);
}

bool isStrum(const std::span<const SoundingNote> struckNotes)
{
    return noteNumbersOf(struckNotes).size() >= kMinStrummedNoteCount;
}

bool isSingleNote(const std::span<const SoundingNote> struckNotes)
{
    return noteNumbersOf(struckNotes).size() == 1;
}

struct Onset
{
    double time = 0.0;
    double barStart = 0.0;
    std::int32_t beatIndex = 0;
    bool isFirstInBar = true;
    std::vector<SoundingNote> struckNotes;
    std::vector<SoundingNote> ringingNotes;
    bool canBePassingTone = false;
    bool startsNewTriad = false;
    std::size_t riffOnsetCount = 0;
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

std::vector<SoundingNote> notesBelow(const std::span<const SoundingNote> notes, const std::int32_t noteNumber)
{
    return notes | std::views::filter([noteNumber](const SoundingNote& note) { return note.note < noteNumber; }) |
           std::ranges::to<std::vector>();
}

bool isStillSounding(const SoundingNote& chordNote, const SoundingNote& laterNote)
{
    return snapped(chordNote.end - laterNote.start) > kMaxLateReleaseBeats || ringTogether(chordNote, laterNote);
}

std::vector<SoundingNote> stillSoundingChord(const std::vector<SoundingNote>& chordNotes, const SoundingNote& laterNote)
{
    const auto soundingChordNotes = chordNotes |
                                    std::views::filter([&laterNote](const SoundingNote& chordNote)
                                                       { return isStillSounding(chordNote, laterNote); }) |
                                    std::ranges::to<std::vector>();
    if (noteNumbersOf(soundingChordNotes).size() < kMinSoundingChordNoteCount)
    {
        return {};
    }
    return isStrum(soundingChordNotes) ? soundingChordNotes : chordNotes;
}

std::pair<std::int32_t, double> noteNumberAndLength(const SoundingNote& note)
{
    return {note.note, note.length()};
}

bool isAboveAll(const SoundingNote& note, const std::span<const SoundingNote> chordNotes)
{
    return std::ranges::all_of(chordNotes,
                               [&note](const SoundingNote& chordNote) { return chordNote.note < note.note; });
}

bool isShortNoteOverChord(const std::span<const SoundingNote> chordNotes, const SoundingNote& note)
{
    return isStrum(chordNotes) && isAboveAll(note, chordNotes) &&
           std::ranges::all_of(chordNotes, [&note](const SoundingNote& chordNote)
                               { return note.length() < kMaxMelodyNoteLengthRatio * chordNote.length(); });
}

// The third of a chord is often its top note, as in an open D.
bool isMelodyStruckWithChord(const std::span<const SoundingNote> notesBelowHighest, const SoundingNote& highest)
{
    return isShortNoteOverChord(notesBelowHighest, highest) &&
           pitchClassesOf(notesBelowHighest).size() >= kTriadPitchClassCount;
}

bool isMelodyOverHeldChord(const std::span<const SoundingNote> chordNotes,
                           const std::span<const SoundingNote> notesBelowHighest, const SoundingNote& highest)
{
    return isShortNoteOverChord(chordNotes, highest) &&
           std::ranges::none_of(notesBelowHighest,
                                [chordNotes](const SoundingNote& note) { return isAboveAll(note, chordNotes); });
}

std::vector<SoundingNote> withoutMelody(const std::span<const SoundingNote> notes)
{
    std::vector<SoundingNote> remaining;
    std::vector<SoundingNote> chordNotes;
    for (const auto struckNotes : notesByOnset(notes))
    {
        const auto& highest = std::ranges::max(struckNotes, {}, &noteNumberAndLength);
        const auto notesBelowHighest = notesBelow(struckNotes, highest.note);
        chordNotes = stillSoundingChord(chordNotes, highest);
        const bool chordIsStruck = isStrum(struckNotes);
        const bool highestIsMelody = chordIsStruck ? isMelodyStruckWithChord(notesBelowHighest, highest)
                                                   : isMelodyOverHeldChord(chordNotes, notesBelowHighest, highest);
        if (chordIsStruck)
        {
            chordNotes = isShortNoteOverChord(notesBelowHighest, highest)
                             ? notesBelowHighest
                             : struckNotes | std::ranges::to<std::vector>();
        }
        std::ranges::copy(highestIsMelody ? std::span<const SoundingNote>(notesBelowHighest) : struckNotes,
                          std::back_inserter(remaining));
    }
    return remaining;
}

bool isStepFromAny(const SoundingNote& note, const std::span<const SoundingNote> others)
{
    return std::ranges::any_of(others,
                               [&note](const SoundingNote& other)
                               {
                                   const std::int32_t semitones = std::abs(other.note - note.note);
                                   return semitones > 0 && semitones <= kMaxStepSemitones;
                               });
}

void markPossiblePassingTones(const std::span<Onset> onsets)
{
    for (std::size_t index = 1; index + 1 < onsets.size(); ++index)
    {
        auto& onset = onsets[index];
        const auto& struckNote = onset.struckNotes.front();
        onset.canBePassingTone = isSingleNote(onset.struckNotes) &&
                                 isStepFromAny(struckNote, onsets[index - 1].struckNotes) &&
                                 isStepFromAny(struckNote, onsets[index + 1].struckNotes);
    }
}

bool areInSameBar(const Onset& first, const Onset& second)
{
    return first.barStart == second.barStart;
}

std::int32_t beatIndexAt(const theory::Meter& meter, const double time)
{
    const auto signature = theory::signatureAt(meter, time);
    const bool isCompound =
        signature.denominator >= kMinCompoundDenominator && signature.numerator % kUnitsPerCompoundBeat == 0;
    const auto unitInBar = static_cast<std::int32_t>(theory::barPosition(meter, time).beatInBar - 1.0);
    return isCompound ? unitInBar / kUnitsPerCompoundBeat : unitInBar;
}

bool areInSameBeat(const Onset& first, const Onset& second)
{
    return areInSameBar(first, second) && first.beatIndex == second.beatIndex;
}

theory::PitchClassSet struckPitchClassesOf(const std::span<const Onset> onsets)
{
    return pitchClassesOf(onsets | std::views::transform(&Onset::struckNotes) | std::views::join |
                          std::ranges::to<std::vector>());
}

bool areDifferentTriads(const theory::PitchClassSet first, const theory::PitchClassSet second)
{
    return first != second && isTriad(first) && isTriad(second);
}

std::int32_t lowestStruckNote(const Onset& onset)
{
    return std::ranges::min(onset.struckNotes | std::views::transform(&SoundingNote::note));
}

std::int32_t highestStruckNote(const Onset& onset)
{
    return std::ranges::max(onset.struckNotes | std::views::transform(&SoundingNote::note));
}

bool beginsOnLowestNote(const std::span<const Onset> onsets)
{
    return lowestStruckNote(onsets.front()) == std::ranges::min(onsets | std::views::transform(&lowestStruckNote));
}

// An arpeggio that goes up and back down turns around on a note above the ones before it.
bool continuesDownFromTop(const std::span<const Onset> earlierOnsets, const std::span<const Onset> onsets)
{
    return !earlierOnsets.empty() && beginsOnLowestNote(earlierOnsets) && !beginsOnLowestNote(onsets) &&
           lowestStruckNote(onsets.front()) >
               std::ranges::max(earlierOnsets | std::views::transform(&highestStruckNote));
}

void markNewTriadsOnBeats(const std::span<Onset> onsets)
{
    std::span<const Onset> previousBeat;
    theory::PitchClassSet arpeggioPitchClasses;
    for (const auto beat : onsets | std::views::chunk_by(&areInSameBeat))
    {
        auto& firstOnset = beat.front();
        const auto pitchClasses = struckPitchClassesOf(beat);
        const auto previousPitchClasses = struckPitchClassesOf(previousBeat);
        // A lick before the arpeggios can have the notes of a later triad.
        if (firstOnset.isFirstInBar || !isTriadOrSeventh(previousPitchClasses))
        {
            arpeggioPitchClasses = {};
        }
        // A held bass note can ring under both triads.
        const bool previousTriadEnded = noteNumbersOf(firstOnset.ringingNotes).size() <= 1;
        const bool continuesArpeggio =
            continuesDownFromTop(previousBeat, beat) || pitchClasses.isSubsetOf(arpeggioPitchClasses);
        firstOnset.startsNewTriad =
            previousTriadEnded && !continuesArpeggio && areDifferentTriads(previousPitchClasses, pitchClasses);
        arpeggioPitchClasses = continuesArpeggio ? arpeggioPitchClasses | pitchClasses : pitchClasses;
        previousBeat = beat;
    }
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
                          .beatIndex = beatIndexAt(meter, time + kMaxEarlyStartBeats),
                          .isFirstInBar = onsets.empty() || onsets.back().barStart != barStart,
                          .struckNotes = struckNotes | std::ranges::to<std::vector>(),
                          .ringingNotes = ringing | std::ranges::to<std::vector>()});
        std::ranges::copy(struckNotes, std::back_inserter(held));
    }
    markPossiblePassingTones(onsets);
    markNewTriadsOnBeats(onsets);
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
        hasStrum_ = isStrum(first.struckNotes);
        hasOnlySingleNotes_ = noteNumbers_.size() == 1;
        hasOnlySingleNotesBesidesBass_ = hasAtMostOneNoteBesidesBass(first);
    }

    bool tryAdd(const Onset& onset)
    {
        if (!isStrum(onset.struckNotes))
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
        hasStrum_ = hasStrum_ || isStrum(onset.struckNotes);
        hasOnlySingleNotes_ = hasOnlySingleNotes_ && isSingleNote(onset.struckNotes);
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
        return notesRequiredToRing_.empty() && isSingleNote(onset.struckNotes);
    }

    [[nodiscard]] bool ringsOnThrough(const Onset& onset) const
    {
        if (onset.ringingNotes.empty())
        {
            return false;
        }
        const bool allRequiredNotesRing = std::ranges::includes(onset.ringingNotes, notesRequiredToRing_);
        return allRequiredNotesRing ||
               (!isStrum(onset.struckNotes) && noteNumbersOf(onset.ringingNotes).size() > 1 &&
                pitchClassesOf(onset.struckNotes).isSubsetOf(pitchClassesOf(onset.ringingNotes)));
    }

    [[nodiscard]] bool canJoin(const Onset& onset) const
    {
        if (onset.barStart != barStart_ || (isStrum(onset.struckNotes) && !repeatsNotesAfterBassEnded(onset)) ||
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
            return isSingleNote(onset.struckNotes) && isTriadOrSeventh(pitchClassesAfter);
        }
        return isSingleNote(onset.struckNotes) || pitchClassesAfter.size() < kTriadPitchClassCount ||
               isTriad(pitchClassesAfter) || completesTriadWithoutBass(onset);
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
        const std::int32_t highestNote = highestStruckNote(onset);
        return std::ranges::any_of(onset.ringingNotes, [&](const SoundingNote& ringing)
                                   { return ringing.note != firstBassNote_ && ringing.note < highestNote; });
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
        pitchClasses = pitchClasses | pitchClassesOf(onset.ringingNotes) | pitchClassesOf(onset.struckNotes);
    }
    return pitchClasses;
}

bool changesTriad(const std::span<const Onset> onsets, const bool isBassSounding)
{
    const auto firstHalf = onsets.first(onsets.size() / 2);
    const auto secondHalf = onsets.subspan(firstHalf.size());
    const bool changesHalfway = firstHalf.size() == secondHalf.size() && !continuesDownFromTop(firstHalf, secondHalf) &&
                                areDifferentTriads(pitchClassesOf(firstHalf), pitchClassesOf(secondHalf));
    // After an arpeggio's bass fades, the notes still ringing can make another triad.
    return changesHalfway || (isBassSounding && areDifferentTriads(pitchClassesOf(onsets.first(onsets.size() - 1)),
                                                                   pitchClassesOf(onsets.last(1))));
}

// A chord can start on any note.
theory::PitchClassSet chordPitchClassesOf(const std::span<const Onset> onsets)
{
    auto pitchClasses = pitchClassesOf(onsets.first(1));
    for (const auto& onset : onsets | std::views::filter([](const Onset& onset) { return !onset.canBePassingTone; }))
    {
        pitchClasses = pitchClasses | pitchClassesOf(std::span(&onset, 1));
    }
    return pitchClasses;
}

bool isChordOnset(const Onset& onset, const theory::PitchClassSet chordPitchClasses)
{
    return pitchClassesOf(onset.struckNotes).isSubsetOf(chordPitchClasses);
}

std::vector<Onset> withoutPassingTones(const std::span<const Onset> onsets)
{
    const auto chordPitchClasses = chordPitchClassesOf(onsets);
    return onsets |
           std::views::filter([chordPitchClasses](const Onset& onset)
                              { return isChordOnset(onset, chordPitchClasses); }) |
           std::ranges::to<std::vector>();
}

bool formsOneChord(const ChordCandidate& candidate, const std::span<const Onset> onsets)
{
    return candidate.formsChord() && !changesTriad(onsets, candidate.isBassSounding());
}

std::optional<ChordCandidate> chordCandidateOf(const std::span<const Onset> onsets)
{
    std::optional candidate(ChordCandidate(onsets.front()));
    for (const auto& onset : onsets.subspan(1))
    {
        if (!candidate->tryAdd(onset))
        {
            return std::nullopt;
        }
    }
    return candidate;
}

struct ChordOption
{
    std::size_t onsetCount = 0;
    bool hasPassingTones = false;
};

struct Partition
{
    ChordOption firstChord;
    std::size_t chordCount = 0;
    std::size_t firstInBarChordCount = 0;
    std::size_t sumOfSquaredOnsetCounts = 0;
};

// The sum of squares is smallest when the chords share the onsets evenly.
// A C arpeggio with a passing A is C, not C6.
bool isBetter(const Partition& partition, const Partition& other)
{
    return std::tie(partition.chordCount, other.firstInBarChordCount, partition.sumOfSquaredOnsetCounts,
                    other.firstChord.onsetCount, other.firstChord.hasPassingTones) <
           std::tie(other.chordCount, partition.firstInBarChordCount, other.sumOfSquaredOnsetCounts,
                    partition.firstChord.onsetCount, partition.firstChord.hasPassingTones);
}

std::vector<std::size_t> chordOnsetCounts(const std::span<const Onset> onsets)
{
    ChordCandidate candidate(onsets.front());
    std::vector<std::size_t> counts{1};
    for (std::size_t index = 1; index < onsets.size() && candidate.tryAdd(onsets[index]); ++index)
    {
        const std::size_t count = index + 1;
        if (candidate.ringsTogether() || formsOneChord(candidate, onsets.first(count)))
        {
            counts.push_back(count);
        }
    }
    return counts;
}

std::span<const Onset> firstBarOf(const std::span<const Onset> onsets)
{
    const auto barEnd =
        std::ranges::find_if_not(onsets, [&onsets](const Onset& onset) { return areInSameBar(onsets.front(), onset); });
    return {onsets.begin(), barEnd};
}

// Building the chord for every count is slow in long bars.
std::vector<ChordOption> chordOptionsWithPassingTones(const std::span<const Onset> onsets)
{
    std::vector<ChordOption> options;
    if (std::ranges::none_of(onsets, &Onset::canBePassingTone))
    {
        return options;
    }
    theory::PitchClassSet chordPitchClasses;
    std::vector<Onset> chordOnsets;
    std::optional<ChordCandidate> candidate;
    for (std::size_t count = 1; count <= onsets.size(); ++count)
    {
        const auto& lastOnset = onsets[count - 1];
        if (const auto pitchClasses = chordPitchClassesOf(onsets.first(count)); pitchClasses != chordPitchClasses)
        {
            chordPitchClasses = pitchClasses;
            chordOnsets = withoutPassingTones(onsets.first(count));
            candidate = chordCandidateOf(chordOnsets);
        }
        else if (isChordOnset(lastOnset, chordPitchClasses))
        {
            chordOnsets.push_back(lastOnset);
            if (candidate && !candidate->tryAdd(lastOnset))
            {
                candidate.reset();
            }
        }
        const std::size_t passingToneCount = count - chordOnsets.size();
        if (candidate && passingToneCount > 0 &&
            chordOnsets.size() >= kMinChordOnsetsPerPassingTone * passingToneCount &&
            formsOneChord(*candidate, chordOnsets))
        {
            options.push_back({.onsetCount = count, .hasPassingTones = true});
        }
    }
    return options;
}

std::vector<ChordOption> chordOptions(const std::span<const Onset> onsets)
{
    auto options = chordOptionsWithPassingTones(firstBarOf(onsets));
    if (const std::size_t riffOnsetCount = onsets.front().riffOnsetCount; riffOnsetCount > 0)
    {
        options.push_back({.onsetCount = riffOnsetCount});
    }
    for (const std::size_t count : chordOnsetCounts(onsets))
    {
        options.push_back({.onsetCount = count});
    }
    return options;
}

// A longer chord can use up notes the next one needs.
std::vector<Partition> bestPartitions(const std::span<const Onset> onsets)
{
    std::vector<Partition> best(onsets.size() + 1);
    std::size_t nextTriadIndex = onsets.size();
    for (std::size_t firstOnsetIndex = onsets.size(); firstOnsetIndex-- > 0;)
    {
        const auto partitionWith = [&](const ChordOption& chord)
        {
            const std::size_t count = chord.onsetCount;
            const auto& remaining = best[firstOnsetIndex + count];
            return Partition{.firstChord = chord,
                             .chordCount = remaining.chordCount + 1,
                             .firstInBarChordCount =
                                 remaining.firstInBarChordCount + (onsets[firstOnsetIndex].isFirstInBar ? 1 : 0),
                             .sumOfSquaredOnsetCounts = remaining.sumOfSquaredOnsetCounts + count * count};
        };
        const auto options = chordOptions(onsets.subspan(firstOnsetIndex, nextTriadIndex - firstOnsetIndex));
        best[firstOnsetIndex] = std::ranges::min(options | std::views::transform(partitionWith), &isBetter);
        if (onsets[firstOnsetIndex].startsNewTriad)
        {
            nextTriadIndex = firstOnsetIndex;
        }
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
        const auto [onsetCount, hasPassingTones] = best[onsetIndex].firstChord;
        const auto chordOnsets = onsets.subspan(onsetIndex, onsetCount);
        auto& group = groups.emplace_back(noteGroupOf(chordOnsets));
        if (hasPassingTones)
        {
            group.notes = noteGroupOf(withoutPassingTones(chordOnsets)).notes;
        }
        onsetIndex += onsetCount;
        if (onsetIndex < onsets.size())
        {
            group.lengthBeats = std::min(group.lengthBeats, onsets[onsetIndex].time - group.startBeats);
        }
    }
    return groups;
}

bool haveSameNotesAndRhythm(const std::span<const Onset> bar, const std::span<const Onset> otherBar)
{
    return std::ranges::equal(bar, otherBar,
                              [](const Onset& first, const Onset& second)
                              {
                                  const double firstOffset = first.time - first.barStart;
                                  const double secondOffset = second.time - second.barStart;
                                  return noteNumbersOf(first.struckNotes) == noteNumbersOf(second.struckNotes) &&
                                         std::abs(firstOffset - secondOffset) <= kMaxRhythmDifferenceBeats;
                              });
}

bool mostlyMovesByLeap(const std::span<const Onset> bar)
{
    const auto isLeap = [](const auto& neighbours)
    {
        const auto& [from, to] = neighbours;
        return std::abs(to.struckNotes.front().note - from.struckNotes.front().note) > kMaxStepSemitones;
    };
    const auto moves = std::views::zip(bar, bar.subspan(1));
    return 2 * std::ranges::count_if(moves, isLeap) > std::ranges::ssize(moves);
}

bool hasSingleNoteGroups(const std::span<const Onset> bar, const std::span<const NoteGroup> groupsWithoutRiffs)
{
    const std::ranges::subrange barGroups(
        std::ranges::lower_bound(groupsWithoutRiffs, bar.front().time, {}, &NoteGroup::startBeats),
        std::ranges::upper_bound(groupsWithoutRiffs, bar.back().time, {}, &NoteGroup::startBeats));
    return std::ranges::any_of(barGroups, [](const NoteGroup& group)
                               { return theory::PitchClassSet::of(group.notes).size() == 1; });
}

bool hasDifferentTriadsOnBeats(const std::span<const Onset> bar)
{
    const auto triads = bar | std::views::chunk_by(&areInSameBeat) | std::views::transform(&struckPitchClassesOf) |
                        std::views::filter(&isTriad) | std::ranges::to<std::vector>();
    return std::ranges::adjacent_find(triads, std::not_equal_to{}) != triads.end();
}

bool canBeRiff(const std::span<const Onset> bar, const std::span<const NoteGroup> groupsWithoutRiffs)
{
    return std::ranges::all_of(bar, [](const Onset& onset) { return isSingleNote(onset.struckNotes); }) &&
           struckPitchClassesOf(bar).size() > 1 && mostlyMovesByLeap(bar) &&
           hasSingleNoteGroups(bar, groupsWithoutRiffs);
}

std::vector<std::span<Onset>> riffBars(const std::span<Onset> onsets, const theory::Meter& meter,
                                       const std::span<const NoteGroup> groupsWithoutRiffs)
{
    const auto bars = onsets | std::views::chunk_by(&areInSameBar) | std::ranges::to<std::vector>();
    std::vector<std::span<Onset>> riffs;
    for (const auto& [bar, nextBar] : std::views::zip(bars, bars | std::views::drop(1)))
    {
        const bool areNeighbours = theory::barStartAt(meter, bar.front().barStart).bar + 1 ==
                                   theory::barStartAt(meter, nextBar.front().barStart).bar;
        if (areNeighbours && haveSameNotesAndRhythm(bar, nextBar) && !hasDifferentTriadsOnBeats(bar) &&
            !hasDifferentTriadsOnBeats(nextBar) && canBeRiff(bar, groupsWithoutRiffs))
        {
            riffs.push_back(bar);
            riffs.push_back(nextBar);
        }
    }
    return riffs;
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
    auto onsets = onsetsOf(withoutMelody(soundingNotes(events)), meter);
    auto groupsWithoutRiffs = noteGroupsOf(onsets);
    const auto riffs = riffBars(onsets, meter, groupsWithoutRiffs);
    if (riffs.empty())
    {
        return groupsWithoutRiffs;
    }
    for (const auto riff : riffs)
    {
        riff.front().riffOnsetCount = riff.size();
    }
    return noteGroupsOf(onsets);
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
