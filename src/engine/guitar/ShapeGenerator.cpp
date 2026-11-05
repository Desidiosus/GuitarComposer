// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/ShapeGenerator.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"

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

using theory::Interval;
using theory::kSemitonesPerOctave;
using theory::PitchClassSet;
using theory::positiveModulo;

constexpr std::int32_t kDyadTones = 2;
constexpr std::size_t kMinTonesForOptionalRoot = 4;

struct ChordTones
{
    PitchClassSet allowed;
    PitchClassSet required;
    std::int32_t root = 0;
    std::optional<std::int32_t> bass;
    std::vector<std::pair<std::int32_t, Interval>> intervals;
};

PitchClassSet optionalTones(const theory::Chord& chord, const theory::Catalogue* catalogue)
{
    if (catalogue != nullptr)
    {
        if (const auto* quality = catalogue->bestQualityWithMask(chord.rootRelativeMask()))
        {
            return theory::pitchClassMask(quality->optional);
        }
    }
    return chord.hasInterval(theory::kPerfectFifth) ? PitchClassSet::of({theory::kPerfectFifth.pitchClassOffset()})
                                                    : PitchClassSet{};
}

ChordTones tonesOf(const theory::Chord& chord, const theory::Catalogue* catalogue)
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
        optional = optional.with(theory::kPerfectUnison.pitchClassOffset());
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

class Search
{
  public:
    Search(const theory::Chord& chord, const Profile& profile, const ShapeSources& sources)
        : profile_(profile), sources_(sources), tones_(tonesOf(chord, sources.catalogue)),
          strings_(profile.tuning.stringCount()),
          minSounding_(tones_.allowed.size() <= kDyadTones ? kDyadTones : profile.minSoundingStrings()),
          frets_(static_cast<std::size_t>(strings_), kMutedString), stringIntervals_(profile.tuning.intervals())
    {
        for (std::int32_t string = 0; string < strings_; ++string)
        {
            notesAtCapo_.push_back(profile.tuning.openMidi(string) + profile.capo);
        }
    }

    std::vector<RankedShape> run()
    {
        for (window_ = 1; window_ <= profile_.fretsAboveCapo(); ++window_)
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

    [[nodiscard]] bool canStartThisWindow(const State& state, const std::int32_t string) const
    {
        const bool frettedAtWindow = ((state.fretsUsed >> window_) & 1u) != 0;
        return frettedAtWindow || string <= lastStringAtWindowFret_ || (window_ == 1 && state.fretsUsed == 0);
    }

    struct Candidate
    {
        Shape shape;
        Fingering fingering;
        ShapeFacts facts;
        double score = 0.0;
        std::int32_t lowestFret = 0;
    };

    using Rank = std::tuple<double, std::int32_t, const Shape&>;

    static Rank rankOf(const Candidate& candidate) { return {candidate.score, candidate.lowestFret, candidate.shape}; }

    static bool rankedBefore(const Candidate& a, const Candidate& b) { return rankOf(a) < rankOf(b); }

    [[nodiscard]] bool worthKeeping(const Candidate& candidate) const
    {
        if (candidates_.size() < sources_.limit)
        {
            return true;
        }
        return !candidates_.empty() && rankedBefore(candidate, candidates_.front());
    }

    void keep(Candidate candidate)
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
                rankShape(candidate.shape, candidate.fingering, candidate.facts, profile_, sources_.weights));
        }
        return best;
    }

    [[nodiscard]] std::int32_t noteAt(const std::int32_t string, const std::int32_t fret) const
    {
        return notesAtCapo_[static_cast<std::size_t>(string)] + fret;
    }

    [[nodiscard]] std::int32_t pitchClassAt(const std::int32_t string, const std::int32_t fret) const
    {
        return positiveModulo(noteAt(string, fret), kSemitonesPerOctave);
    }

    void collectCandidates()
    {
        const std::int32_t top = std::min(window_ + profile_.maxSpan - 1, profile_.fretsAboveCapo());
        stringOptions_.assign(static_cast<std::size_t>(strings_), {kMutedString});
        reach_.assign(static_cast<std::size_t>(strings_) + 1, PitchClassSet{});
        lastStringAtWindowFret_ = -1;
        for (std::int32_t string = strings_ - 1; string >= 0; --string)
        {
            auto& options = stringOptions_[static_cast<std::size_t>(string)];
            auto reachable = reach_[static_cast<std::size_t>(string) + 1];
            for (std::int32_t fret = 0; fret <= top; fret = fret == 0 ? window_ : fret + 1)
            {
                if (const std::int32_t pitchClass = pitchClassAt(string, fret); tones_.allowed.contains(pitchClass))
                {
                    options.push_back(fret);
                    reachable = reachable.with(pitchClass);
                    if (fret == window_)
                    {
                        lastStringAtWindowFret_ = std::max(lastStringAtWindowFret_, string);
                    }
                }
            }
            reach_[static_cast<std::size_t>(string)] = reachable;
        }
    }

    void visit(const std::int32_t string, const State& state)
    {
        if (state.sounding + (strings_ - string) < minSounding_)
        {
            return;
        }
        if (!tones_.required.isSubsetOf(state.covered | reach_[static_cast<std::size_t>(string)]))
        {
            return;
        }
        if (std::popcount(state.fretsUsed) > profile_.maxFingers || !canStartThisWindow(state, string))
        {
            return;
        }
        if (string == strings_)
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
        const std::int32_t bass = positiveModulo(state.lowestNote, kSemitonesPerOctave);
        if (tones_.bass && bass != *tones_.bass)
        {
            return;
        }

        Shape shape{frets_};
        const auto key = ShapeKey::of(shape, stringIntervals_);
        const auto* stored = sources_.library != nullptr ? sources_.library->fingeringFor(key) : nullptr;
        auto fingering = fingeringFor(shape, stored);
        if (!fingering)
        {
            return;
        }

        auto facts = factsFor(state, bass, key, stored != nullptr);
        const auto [difficulty, score] = scoreShape(shape, *fingering, facts, profile_, sources_.weights);
        if (!profile_.preferences.difficulties.contains(difficultyLevel(difficulty, sources_.weights)))
        {
            return;
        }
        const std::int32_t lowestFret = shape.lowestFret().value_or(0);
        Candidate candidate{.shape = std::move(shape),
                            .fingering = *std::move(fingering),
                            .facts = std::move(facts),
                            .score = score,
                            .lowestFret = lowestFret};
        if (worthKeeping(candidate))
        {
            keep(std::move(candidate));
        }
    }

    std::optional<Fingering> fingeringFor(const Shape& shape, const Fingering* stored) const
    {
        if (stored != nullptr && stored->fingerCount() <= profile_.maxFingers)
        {
            return *stored;
        }
        return fingerShape(shape, profile_.maxFingers);
    }

    [[nodiscard]] ShapeFacts factsFor(const State& state, const std::int32_t bass, const ShapeKey& key,
                                      const bool inLibrary) const
    {
        ShapeFacts facts;
        facts.rootInBass = tones_.bass.has_value() || bass == tones_.root;
        for (const auto& [relative, interval] : tones_.intervals)
        {
            if (!state.covered.contains(tones_.root + relative))
            {
                facts.omitted.push_back(interval);
            }
        }
        if (sources_.known != nullptr && sources_.known->contains(key))
        {
            facts.familiarity = Familiarity::Known;
        }
        else if (inLibrary)
        {
            facts.familiarity = Familiarity::Familiar;
        }
        return facts;
    }

    const Profile& profile_;
    const ShapeSources& sources_;
    ChordTones tones_;
    std::int32_t strings_ = 0;
    std::int32_t minSounding_ = 0;
    std::int32_t window_ = 1;
    std::vector<std::int32_t> frets_;
    std::vector<std::int32_t> stringIntervals_;
    std::vector<std::int32_t> notesAtCapo_;
    std::vector<std::vector<std::int32_t>> stringOptions_;
    std::vector<PitchClassSet> reach_;
    std::int32_t lastStringAtWindowFret_ = -1;
    std::vector<Candidate> candidates_;
};

} // namespace

ShapeSources Setup::sources(const theory::Catalogue& catalogue, const std::size_t limit) const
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
