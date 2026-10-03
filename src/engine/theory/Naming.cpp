// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Naming.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Harte.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <tuple>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

struct TriadShape
{
    std::string_view pop;
    std::string_view jazz;
    std::string_view longName;
    Interval third;
    Interval fifth;
};

constexpr std::array<TriadShape, 6> kTriadShapes{{
    {.pop = "", .jazz = "", .longName = "major", .third = kMajorThird, .fifth = kPerfectFifth},
    {.pop = "m", .jazz = "-", .longName = "minor", .third = kMinorThird, .fifth = kPerfectFifth},
    {.pop = "sus4",
     .jazz = "sus4",
     .longName = "suspended fourth",
     .third = kPerfectFourth,
     .fifth = kPerfectFifth},
    {.pop = "sus2",
     .jazz = "sus2",
     .longName = "suspended second",
     .third = kMajorSecond,
     .fifth = kPerfectFifth},
    {.pop = "dim", .jazz = "°", .longName = "diminished", .third = kMinorThird, .fifth = kDiminishedFifth},
    {.pop = "aug", .jazz = "+", .longName = "augmented", .third = kMajorThird, .fifth = kAugmentedFifth},
}};

bool isPlainTriad(const std::vector<Interval>& formula)
{
    if (formula.size() != 3)
    {
        return false;
    }
    return std::ranges::any_of(kTriadShapes,
                               [&](const TriadShape& shape)
                               {
                                   return shape.pop != "sus4" && shape.pop != "sus2" &&
                                          formula[1] == shape.third && formula[2] == shape.fifth;
                               });
}

Interval extensionFor(const int offset, const bool majorThird, const bool minorThird)
{
    auto interval = intervalForSemitones(offset);
    if (majorThird && interval == kMinorThird)
    {
        interval = enharmonic(interval, -1);
    }
    else if (minorThird && interval == kMajorThird)
    {
        interval = enharmonic(interval, 1);
    }

    if (const int number = interval.number(); number == 2 || number == 4 || number == 6)
    {
        return Interval(number + kLettersPerOctave, interval.alteration());
    }
    return interval;
}

std::string withAccidentals(const std::string_view symbol, const Accidentals accidentals)
{
    if (accidentals == Accidentals::Ascii)
    {
        return std::string(symbol);
    }

    std::string result;
    for (std::size_t i = 0; i < symbol.size(); ++i)
    {
        const auto rest = symbol.substr(i);
        const bool beforeDigit = i + 1 < symbol.size() && symbol[i + 1] >= '0' && symbol[i + 1] <= '9';
        if (rest.starts_with(kAsciiSharp))
        {
            result += kUnicodeSharp;
        }
        else if (rest.starts_with(kAsciiFlat) && beforeDigit)
        {
            result += kUnicodeFlat;
        }
        else
        {
            result += symbol[i];
        }
    }
    return result;
}

std::optional<std::size_t> triadIndex(const Chord& chord)
{
    for (std::size_t index = 0; index < kTriadShapes.size(); ++index)
    {
        if (chord.hasInterval(kTriadShapes[index].third) && chord.hasInterval(kTriadShapes[index].fifth))
        {
            return index;
        }
    }
    return std::nullopt;
}

std::string bassText(const Chord& chord, const DisplayOptions& options)
{
    if (!options.showSlashBass || !chord.bass())
    {
        return "";
    }
    const auto bass = formatNote(*chord.bass(), options.accidentals);
    return options.symbolStyle == SymbolStyle::Long ? " over " + bass : "/" + bass;
}

std::string_view triadSymbol(const TriadShape& shape, const SymbolStyle style)
{
    switch (style)
    {
    case SymbolStyle::Jazz:
        return shape.jazz;
    case SymbolStyle::Long:
        return shape.longName;
    case SymbolStyle::Pop:
    case SymbolStyle::Harte:
        break;
    }
    return shape.pop;
}

ChordName make(Chord chord, const ChordQuality* quality, const NameRule rule, const bool exact,
               const DisplayOptions& options)
{
    ChordName name{
        .chord = std::move(chord), .quality = quality, .rule = rule, .text = "", .exactMatch = exact};
    name.text = renderName(name, options);
    return name;
}

Note spellBass(const Note root, const std::vector<Interval>& formula, const int bassPitchClass,
               const SpellingContext& context, const SpellingPolicy policy)
{
    for (const auto& interval : formula)
    {
        if (const Note note = transpose(root, interval); note.pitchClass() == bassPitchClass)
        {
            return note;
        }
    }
    return spell(bassPitchClass, context, policy);
}

std::optional<Note> slashBass(const Note root, const std::vector<Interval>& formula, const int bassPitchClass,
                              const SpellingContext& context, const SpellingPolicy policy)
{
    if (bassPitchClass == root.pitchClass())
    {
        return std::nullopt;
    }
    return spellBass(root, formula, bassPitchClass, context, policy);
}

struct DictionaryMatch
{
    int root;
    const ChordQuality* quality;
    bool exact;
};

struct Candidate
{
    int root;
    const ChordQuality* quality;
    bool exact;
    std::size_t order;
};

std::vector<Candidate> fittingCandidates(const NoteInput& input, const Catalogue& catalogue)
{
    std::vector<Candidate> candidates;
    for (const int root : input.pitchClasses.pitchClasses())
    {
        const auto relative = input.pitchClasses.transposed(-root);
        for (std::size_t index = 0; index < catalogue.qualities().size(); ++index)
        {
            const auto& quality = catalogue.qualities()[index];
            if (quality.fits(relative))
            {
                candidates.push_back(
                    {.root = root, .quality = &quality, .exact = relative == quality.mask, .order = index});
            }
        }
    }
    return candidates;
}

std::optional<DictionaryMatch> bestDictionaryMatch(const NoteInput& input, const Catalogue& catalogue)
{
    const auto candidates = fittingCandidates(input, catalogue);
    if (candidates.empty())
    {
        return std::nullopt;
    }

    const bool threeNotes = input.pitchClasses.size() == 3;
    const auto rank = [&](const Candidate& c)
    {
        return std::tuple{threeNotes && isPlainTriad(c.quality->formula) ? 0 : 1, c.exact ? 0 : 1,
                          c.quality->complexity + (c.root == input.bassPitchClass ? 0 : 1),
                          c.quality->preferred ? 0 : 1, c.order};
    };
    const auto best = *std::ranges::min_element(candidates, {}, rank);
    return DictionaryMatch{.root = best.root, .quality = best.quality, .exact = best.exact};
}

ChordName dictionaryName(const DictionaryMatch& match, const Note root, const NoteInput& input,
                         const SpellingContext& context, const DisplayOptions& options)
{
    const auto relative = input.pitchClasses.transposed(-match.root);
    std::vector<Interval> present;
    for (const auto& interval : match.quality->formula)
    {
        if (relative.contains(interval.pitchClassOffset()))
        {
            present.push_back(interval);
        }
    }

    const auto bass = slashBass(root, present, input.bassPitchClass, context, options.spelling);
    return make(Chord(root, present, bass), match.quality, NameRule::Dictionary, match.exact, options);
}

ChordName dyadName(const Note lower, const Note upper, const DisplayOptions& options)
{
    return make(Chord(lower, {intervalBetween(lower, upper)}), nullptr, NameRule::Dyad, true, options);
}

std::vector<Interval> dyadIntervals(const int semitones)
{
    const auto interval = intervalForSemitones(semitones);
    if (interval.quality() == IntervalQuality::Augmented)
    {
        return {interval, enharmonic(interval, 1)};
    }
    return {interval};
}

std::tuple<int, int, int, bool> dyadSpellingScore(const Note lower, const Note upper,
                                                  const Note preferredLower, const Note preferredUpper)
{
    const int lowerAlteration = std::abs(lower.alteration());
    const int upperAlteration = std::abs(upper.alteration());
    return {(lowerAlteration > 1 ? 1 : 0) + (upperAlteration > 1 ? 1 : 0),
            (lower != preferredLower ? 1 : 0) + (upper != preferredUpper ? 1 : 0),
            lowerAlteration + upperAlteration, lower != preferredLower};
}

std::pair<Note, Note> spellDyad(const int lowerPitchClass, const int upperPitchClass,
                                const SpellingContext& context, const SpellingPolicy policy)
{
    const Note preferredLower = spell(lowerPitchClass, context, policy);
    const Note preferredUpper = spell(upperPitchClass, context, policy);
    const int semitones = positiveModulo(upperPitchClass - lowerPitchClass, kSemitonesPerOctave);

    std::pair best{preferredLower, preferredUpper};
    std::optional<std::tuple<int, int, int, bool>> bestScore;
    for (const Note lower : {preferredLower, spell(lowerPitchClass, {}, SpellingPolicy::Sharps),
                             spell(lowerPitchClass, {}, SpellingPolicy::Flats)})
    {
        for (const auto& interval : dyadIntervals(semitones))
        {
            const Note upper = transpose(lower, interval);
            if (const auto score = dyadSpellingScore(lower, upper, preferredLower, preferredUpper);
                !bestScore || score < *bestScore)
            {
                best = {lower, upper};
                bestScore = score;
            }
        }
    }
    return best;
}

ChordName singleNoteName(const NoteInput& input, const SpellingContext& context,
                         const DisplayOptions& options)
{
    return make(Chord(spell(input.bassPitchClass, context, options.spelling), {}), nullptr,
                input.noteCount > 1 ? NameRule::Octave : NameRule::SingleNote, true, options);
}

int upperPitchClassOf(const NoteInput& input)
{
    return input.pitchClasses.without(input.bassPitchClass).pitchClasses().front();
}

ChordName fallbackDyadName(const NoteInput& input, const SpellingContext& context,
                           const DisplayOptions& options)
{
    const auto [lower, upper] =
        spellDyad(input.bassPitchClass, upperPitchClassOf(input), context, options.spelling);
    return dyadName(lower, upper, options);
}

std::vector<int> rootsBassFirst(const NoteInput& input)
{
    std::vector roots{input.bassPitchClass};
    for (const int pitchClass : input.pitchClasses.pitchClasses())
    {
        if (pitchClass != input.bassPitchClass)
        {
            roots.push_back(pitchClass);
        }
    }
    return roots;
}

bool containsTriad(const PitchClassSet relative, const TriadShape& shape)
{
    return relative.contains(shape.third.pitchClassOffset()) &&
           relative.contains(shape.fifth.pitchClassOffset());
}

std::vector<Interval> triadPlusExtrasFormula(const PitchClassSet relative, const TriadShape& shape)
{
    std::vector formula{kPerfectUnison, shape.third, shape.fifth};
    for (const int offset : relative.pitchClasses())
    {
        if (offset != 0 && offset != shape.third.pitchClassOffset() &&
            offset != shape.fifth.pitchClassOffset())
        {
            formula.push_back(extensionFor(offset, shape.third == kMajorThird, shape.third == kMinorThird));
        }
    }
    return formula;
}

std::optional<ChordName> triadPlusExtrasName(const NoteInput& input, const SpellingContext& context,
                                             const DisplayOptions& options)
{
    for (const int rootPitchClass : rootsBassFirst(input))
    {
        const auto relative = input.pitchClasses.transposed(-rootPitchClass);
        const auto shape = std::ranges::find_if(kTriadShapes, [&](const TriadShape& candidate)
                                                { return containsTriad(relative, candidate); });
        if (shape == kTriadShapes.end())
        {
            continue;
        }

        const auto formula = triadPlusExtrasFormula(relative, *shape);
        const Note root = spell(rootPitchClass, context, options.spelling);
        const auto bass = slashBass(root, formula, input.bassPitchClass, context, options.spelling);
        return make(Chord(root, formula, bass), nullptr, NameRule::TriadPlusExtras, true, options);
    }
    return std::nullopt;
}

ChordName unknownName(const NoteInput& input, const SpellingContext& context, const DisplayOptions& options)
{
    const auto relative = input.pitchClasses.transposed(-input.bassPitchClass);
    std::vector<Interval> formula;
    for (const int offset : relative.pitchClasses())
    {
        formula.push_back(extensionFor(offset, relative.contains(kMajorThird.pitchClassOffset()),
                                       relative.contains(kMinorThird.pitchClassOffset())));
    }
    return make(Chord(spell(input.bassPitchClass, context, options.spelling), formula), nullptr,
                NameRule::Unknown, true, options);
}

ChordName fallbackName(const NoteInput& input, const SpellingContext& context, const DisplayOptions& options)
{
    if (input.pitchClasses.size() == 1)
    {
        return singleNoteName(input, context, options);
    }
    if (input.pitchClasses.size() == 2)
    {
        return fallbackDyadName(input, context, options);
    }
    if (auto name = triadPlusExtrasName(input, context, options))
    {
        return *std::move(name);
    }
    return unknownName(input, context, options);
}

ChordName describeDyad(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options)
{
    auto notes = chord.notes();
    if (chord.bass())
    {
        notes.push_back(*chord.bass());
    }
    const auto spelled = [&](const int pitchClass)
    { return *std::ranges::find(notes, pitchClass, &Note::pitchClass); };
    const auto keepsSpelling = [&](const Chord& named)
    {
        return std::ranges::all_of(named.notes(),
                                   [&](const Note note) { return std::ranges::contains(notes, note); });
    };

    const auto input = NoteInput::fromPitchClasses(chord.pitchClasses(), chord.bassPitchClass());
    if (const auto match = bestDictionaryMatch(input, catalogue))
    {
        if (auto name = dictionaryName(*match, spelled(match->root), input, {}, options);
            keepsSpelling(name.chord))
        {
            return name;
        }
    }
    return dyadName(spelled(input.bassPitchClass), spelled(upperPitchClassOf(input)), options);
}

const ChordQuality* simplestFittingQuality(const PitchClassSet relative, const Catalogue& catalogue)
{
    const ChordQuality* simplest = nullptr;
    for (const auto& quality : catalogue.qualities())
    {
        if (quality.fits(relative) &&
            (simplest == nullptr || std::tuple{quality.complexity, !quality.preferred} <
                                        std::tuple{simplest->complexity, !simplest->preferred}))
        {
            simplest = &quality;
        }
    }
    return simplest;
}

std::string extrasText(const Chord& chord, const TriadShape& shape, const Accidentals accidentals)
{
    std::string extras;
    for (const auto& interval : chord.formula())
    {
        if (interval == kPerfectUnison || interval == shape.third || interval == shape.fifth)
        {
            continue;
        }
        extras += (extras.empty() ? "" : ", ") + interval.token(accidentals);
    }
    return extras;
}

std::string triadPlusExtrasText(const Chord& chord, const std::string& root, const DisplayOptions& options)
{
    const auto& shape = kTriadShapes[*triadIndex(chord)];
    const auto extras = extrasText(chord, shape, options.accidentals);
    const auto triad = std::string(triadSymbol(shape, options.symbolStyle));
    if (options.symbolStyle == SymbolStyle::Long)
    {
        return root + " " + triad + " with " + extras + bassText(chord, options);
    }
    return root + triad + "(" + extras + ")" + bassText(chord, options);
}

std::string noteListText(const Chord& chord, const Accidentals accidentals)
{
    std::string notes;
    for (const auto& note : chord.notes())
    {
        notes += (notes.empty() ? "" : " ") + formatNote(note, accidentals);
    }
    return notes;
}

} // namespace

NoteInput NoteInput::fromMidi(std::span<const int> midiNotes)
{
    NoteInput input;
    if (midiNotes.empty())
    {
        return input;
    }
    for (const int note : midiNotes)
    {
        input.pitchClasses = input.pitchClasses.with(note);
    }
    input.bassPitchClass = positiveModulo(*std::ranges::min_element(midiNotes), kSemitonesPerOctave);
    input.noteCount = static_cast<int>(midiNotes.size());
    return input;
}

NoteInput NoteInput::fromPitchClasses(const PitchClassSet pitchClasses, const int bassPitchClass)
{
    const auto withBass = pitchClasses.with(bassPitchClass);
    return NoteInput{.pitchClasses = withBass,
                     .bassPitchClass = positiveModulo(bassPitchClass, kSemitonesPerOctave),
                     .noteCount = withBass.size()};
}

std::optional<ChordName> nameNotes(const NoteInput& input, const Catalogue& catalogue,
                                   const SpellingContext& context, const DisplayOptions& options)
{
    if (input.pitchClasses.empty())
    {
        return std::nullopt;
    }
    if (const auto match = bestDictionaryMatch(input, catalogue))
    {
        return dictionaryName(*match, spell(match->root, context, options.spelling), input, context, options);
    }
    return fallbackName(input, context, options);
}

ChordName describeChord(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options)
{
    if (chord.pitchClasses().size() == 2)
    {
        return describeDyad(chord, catalogue, options);
    }

    const auto relative = chord.rootRelativeMask();
    if (const auto* exact = catalogue.bestQualityWithMask(relative))
    {
        return make(chord, exact, NameRule::Dictionary, true, options);
    }

    if (const auto* partial = simplestFittingQuality(relative, catalogue);
        partial != nullptr && relative.size() > 1)
    {
        return make(chord, partial, NameRule::Dictionary, false, options);
    }

    if (const int size = relative.size(); size == 1)
    {
        return make(chord, nullptr, NameRule::SingleNote, true, options);
    }
    if (triadIndex(chord))
    {
        return make(chord, nullptr, NameRule::TriadPlusExtras, true, options);
    }
    return make(chord, nullptr, NameRule::Unknown, true, options);
}

std::string renderName(const ChordName& name, const DisplayOptions& options)
{
    const auto& chord = name.chord;
    if (options.symbolStyle == SymbolStyle::Harte)
    {
        return detail::harteSymbol(options.showSlashBass ? chord : chord.withoutBass());
    }

    auto root = formatNote(chord.root(), options.accidentals);
    const bool longStyle = options.symbolStyle == SymbolStyle::Long;

    switch (name.rule)
    {
    case NameRule::Dictionary:
        return root + (longStyle ? " " : "") + renderSymbol(*name.quality, options) +
               bassText(chord, options);
    case NameRule::SingleNote:
        return root;
    case NameRule::Octave:
        return root + " octave";
    case NameRule::PowerChord:
        return root + (longStyle ? " power chord" : "5") + bassText(chord, options);
    case NameRule::Dyad:
    {
        const auto upper = formatNote(chord.notes().back(), options.accidentals);
        return root + "–" + upper + " (" + chord.formula().back().longName() + ")";
    }
    case NameRule::TriadPlusExtras:
        return triadPlusExtrasText(chord, root, options);
    case NameRule::Unknown:
        break;
    }
    return root + "? (" + noteListText(chord, options.accidentals) + ")";
}

std::string renderSymbol(const ChordQuality& quality, const DisplayOptions& options)
{
    const auto& symbol = quality.symbol(options.symbolStyle);
    return options.symbolStyle == SymbolStyle::Long ? symbol : withAccidentals(symbol, options.accidentals);
}

} // namespace guitarcomposer::theory
