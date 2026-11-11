// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordTones.h"

#include "engine/theory/chords/Naming.h"

#include <cstddef>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::size_t kMinTonesForOptionalRoot = 4;

PitchClassSet optionalTones(const Chord& chord, const Catalogue* catalogue)
{
    if (catalogue != nullptr)
    {
        if (const auto* quality = catalogue->bestQualityWithMask(chord.rootRelativeMask()))
        {
            return pitchClassMask(quality->optional);
        }
    }
    return chord.hasInterval(kPerfectFifth) ? PitchClassSet::of({kPerfectFifth.pitchClassOffset()}) : PitchClassSet{};
}

bool isRootless(const ChordTones& tones, const NoteInput& played)
{
    return !tones.bass && !played.pitchClasses.contains(tones.root);
}

bool hasExpectedBass(const ChordTones& tones, const NoteInput& played)
{
    return isRootless(tones, played) || played.bassPitchClass == tones.bass.value_or(tones.root);
}

} // namespace

ChordTones chordTones(const Chord& chord, const Catalogue* catalogue)
{
    ChordTones tones;
    tones.root = chord.root().pitchClass();
    tones.allowed = chord.pitchClasses();
    if (const auto bass = chord.bass())
    {
        tones.bass = bass->pitchClass();
    }

    auto optional = optionalTones(chord, catalogue);
    if (chord.formula().size() >= kMinTonesForOptionalRoot)
    {
        optional = optional.with(kPerfectUnison.pitchClassOffset());
    }
    for (const auto& interval : chord.formula())
    {
        const std::int32_t relative = interval.pitchClassOffset();
        tones.intervals.emplace_back(relative, interval);
        if (!optional.contains(relative))
        {
            tones.required = tones.required.with(tones.root + relative);
        }
    }
    if (tones.bass)
    {
        tones.required = tones.required.with(*tones.bass);
    }
    return tones;
}

std::vector<Interval> omittedIntervals(const ChordTones& tones, const PitchClassSet sounding)
{
    std::vector<Interval> omitted;
    for (const auto& [relative, interval] : tones.intervals)
    {
        if (!sounding.contains(tones.root + relative))
        {
            omitted.push_back(interval);
        }
    }
    return omitted;
}

bool agreesWithNotes(const Chord& chord, const std::span<const std::int32_t> midiNotes, const Catalogue& catalogue)
{
    if (midiNotes.empty())
    {
        return false;
    }
    const auto tones = chordTones(chord, &catalogue);
    const auto played = NoteInput::fromMidi(midiNotes);
    return played.pitchClasses.isSubsetOf(tones.allowed) && tones.required.isSubsetOf(played.pitchClasses) &&
           hasExpectedBass(tones, played);
}

} // namespace guitarcomposer::theory
