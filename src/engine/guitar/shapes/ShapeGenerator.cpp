// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/ShapeGenerator.h"

#include "engine/theory/Constants.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

using theory::pitchClassOf;
using theory::PitchClassSet;

class Search
{
  public:
    Search(const theory::Chord& chord, const Profile& profile, const ShapeSources& sources)
        : profile_(profile), sources_(sources), tones_(theory::chordTones(chord, sources.catalogue)),
          stringCount_(profile.tuning.stringCount()),
          minSounding_(isDyad(tones_) ? kDyadTones : profile.minSoundingStrings()),
          frets_(static_cast<std::size_t>(stringCount_), kMutedString), stringIntervals_(profile.tuning.intervals())
    {
        for (std::int32_t string = 0; string < stringCount_; ++string)
        {
            notesAtCapo_.push_back(profile.tuning.openMidi(string) + profile.capo);
        }
    }

    std::vector<RankedShape> run()
    {
        for (positionFret_ = 1; positionFret_ <= profile_.fretsAboveCapo(); ++positionFret_)
        {
            collectCandidates();
            visit(0, State{});
        }
        return bestShapes();
    }

  private:
    struct State
    {
        std::int32_t sounding = 0;
        PitchClassSet covered;
        std::uint32_t fretsUsed = 0;
        std::int32_t lowestNote = theory::kMidiNoteCount;
    };

    [[nodiscard]] bool canStartAtPosition(const State& state, const std::int32_t string) const
    {
        const bool frettedAtPosition = ((state.fretsUsed >> positionFret_) & 1u) != 0;
        return frettedAtPosition || string <= lastStringAtPositionFret_ || (positionFret_ == 1 && state.fretsUsed == 0);
    }

    struct Candidate
    {
        Shape shape;
        Fingering fingering;
        ShapeTraits traits;
        double score = 0.0;
        std::int32_t lowestFret = 0;
    };

    using Rank = std::tuple<double, std::int32_t, const Shape&>;

    static Rank rankOf(const Candidate& candidate) { return {candidate.score, candidate.lowestFret, candidate.shape}; }

    static bool rankedBefore(const Candidate& a, const Candidate& b) { return rankOf(a) < rankOf(b); }

    [[nodiscard]] bool fitsInTopCandidates(const Candidate& candidate) const
    {
        if (candidates_.size() < sources_.limit)
        {
            return true;
        }
        return !candidates_.empty() && rankedBefore(candidate, candidates_.front());
    }

    void addCandidate(Candidate candidate)
    {
        if (candidates_.size() == sources_.limit)
        {
            std::ranges::pop_heap(candidates_, rankedBefore);
            candidates_.pop_back();
        }
        candidates_.push_back(std::move(candidate));
        std::ranges::push_heap(candidates_, rankedBefore);
    }

    std::vector<RankedShape> bestShapes()
    {
        std::ranges::sort_heap(candidates_, rankedBefore);
        std::vector<RankedShape> best;
        for (const auto& candidate : candidates_)
        {
            best.push_back(
                rankShape(candidate.shape, candidate.fingering, candidate.traits, profile_, sources_.weights));
        }
        return best;
    }

    [[nodiscard]] std::int32_t noteAt(const std::int32_t string, const std::int32_t fret) const
    {
        return notesAtCapo_[static_cast<std::size_t>(string)] + fret;
    }

    [[nodiscard]] std::int32_t pitchClassAt(const std::int32_t string, const std::int32_t fret) const
    {
        return pitchClassOf(noteAt(string, fret));
    }

    void collectCandidates()
    {
        const std::int32_t top = std::min(positionFret_ + profile_.maxSpan - 1, profile_.fretsAboveCapo());
        stringOptions_.assign(static_cast<std::size_t>(stringCount_), {kMutedString});
        playableFrom_.assign(static_cast<std::size_t>(stringCount_) + 1, PitchClassSet{});
        lastStringAtPositionFret_ = -1;
        for (std::int32_t string = stringCount_ - 1; string >= 0; --string)
        {
            auto& options = stringOptions_[static_cast<std::size_t>(string)];
            auto playable = playableFrom_[static_cast<std::size_t>(string) + 1];
            for (std::int32_t fret = 0; fret <= top; fret = fret == 0 ? positionFret_ : fret + 1)
            {
                if (const std::int32_t pitchClass = pitchClassAt(string, fret); tones_.allowed.contains(pitchClass))
                {
                    options.push_back(fret);
                    playable = playable.with(pitchClass);
                    if (fret == positionFret_)
                    {
                        lastStringAtPositionFret_ = std::max(lastStringAtPositionFret_, string);
                    }
                }
            }
            playableFrom_[static_cast<std::size_t>(string)] = playable;
        }
    }

    void visit(const std::int32_t string, const State& state)
    {
        if (state.sounding + (stringCount_ - string) < minSounding_)
        {
            return;
        }
        if (!tones_.required.isSubsetOf(state.covered | playableFrom_[static_cast<std::size_t>(string)]))
        {
            return;
        }
        if (std::popcount(state.fretsUsed) > profile_.maxFingers || !canStartAtPosition(state, string))
        {
            return;
        }
        if (string == stringCount_)
        {
            finish(state);
            return;
        }

        for (const std::int32_t fret : stringOptions_[static_cast<std::size_t>(string)])
        {
            frets_[static_cast<std::size_t>(string)] = fret;
            State next = state;
            if (isSounding(fret))
            {
                ++next.sounding;
                next.covered = next.covered.with(pitchClassAt(string, fret));
                next.lowestNote = std::min(next.lowestNote, noteAt(string, fret));
                if (fret > 0)
                {
                    next.fretsUsed |= std::uint32_t{1} << fret;
                }
            }
            visit(string + 1, next);
        }
        frets_[static_cast<std::size_t>(string)] = kMutedString;
    }

    void finish(const State& state)
    {
        const std::int32_t bass = pitchClassOf(state.lowestNote);
        if (tones_.bass && bass != *tones_.bass)
        {
            return;
        }

        Shape shape{frets_};
        const auto id = ShapeId::of(shape, stringIntervals_);
        const auto* stored = sources_.library != nullptr ? sources_.library->fingeringFor(id) : nullptr;
        auto fingering = storedOrFingered(shape, stored, profile_.maxFingers);
        if (!fingering)
        {
            return;
        }

        auto traits = traitsFor(state, bass, id, stored != nullptr);
        const auto [difficulty, score] = scoreShape(shape, *fingering, traits, profile_, sources_.weights);
        if (!profile_.preferences.difficulties.contains(difficultyLevel(difficulty, sources_.weights)))
        {
            return;
        }
        const std::int32_t lowestFret = shape.lowestFret().value_or(0);
        Candidate candidate{.shape = std::move(shape),
                            .fingering = *std::move(fingering),
                            .traits = std::move(traits),
                            .score = score,
                            .lowestFret = lowestFret};
        if (fitsInTopCandidates(candidate))
        {
            addCandidate(std::move(candidate));
        }
    }

    [[nodiscard]] ShapeTraits traitsFor(const State& state, const std::int32_t bass, const ShapeId& id,
                                        const bool inLibrary) const
    {
        ShapeTraits traits;
        traits.rootInBass = tones_.bass.has_value() || bass == tones_.root;
        traits.omitted = theory::omittedIntervals(tones_, state.covered);
        traits.dyad = isDyad(tones_);
        if (sources_.known != nullptr && sources_.known->contains(id))
        {
            traits.familiarity = Familiarity::Known;
        }
        else if (inLibrary)
        {
            traits.familiarity = Familiarity::Familiar;
        }
        return traits;
    }

    const Profile& profile_;
    const ShapeSources& sources_;
    theory::ChordTones tones_;
    std::int32_t stringCount_ = 0;
    std::int32_t minSounding_ = 0;
    std::int32_t positionFret_ = 1;
    std::vector<std::int32_t> frets_;
    std::vector<std::int32_t> stringIntervals_;
    std::vector<std::int32_t> notesAtCapo_;
    std::vector<std::vector<std::int32_t>> stringOptions_;
    std::vector<PitchClassSet> playableFrom_;
    std::int32_t lastStringAtPositionFret_ = -1;
    std::vector<Candidate> candidates_;
};

} // namespace

ShapeSources VoicingSetup::sources(const theory::Catalogue& catalogue, const std::size_t limit) const
{
    return {.catalogue = &catalogue, .library = library, .known = &known, .weights = {}, .limit = limit};
}

std::vector<RankedShape> generateShapes(const theory::Chord& chord, const Profile& profile, const ShapeSources& sources)
{
    const auto usable = profile.clamped();
    return Search(chord, usable, sources).run();
}

std::optional<RankedShape> bestShape(const theory::Chord& chord, const Profile& profile, const ShapeSources& sources)
{
    auto bestOnly = sources;
    bestOnly.limit = 1;
    auto shapes = generateShapes(chord, profile, bestOnly);
    if (shapes.empty())
    {
        return std::nullopt;
    }
    return std::move(shapes.front());
}

} // namespace guitarcomposer::guitar
